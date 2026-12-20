#include "../include/HospitalSystem.h"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

#include <algorithm>
#include <csignal>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <string>

static volatile sig_atomic_t keepRunning = 1;
static int listenFd = -1;

static void onSignal(int) {
    keepRunning = 0;
}

static std::string decodeUrl(const std::string& src) {
    std::string out;
    out.reserve(src.size());
    for (size_t i = 0; i < src.size(); ++i) {
        if (src[i] == '+') {
            out += ' ';
        } else if (src[i] == '%' && i + 2 < src.size()) {
            try {
                out += static_cast<char>(std::stoi(src.substr(i + 1, 2), nullptr, 16));
                i += 2;
            } catch (...) {
                out += src[i];
            }
        } else {
            out += src[i];
        }
    }
    return out;
}

static std::map<std::string, std::string> parseParams(const std::string& data) {
    std::map<std::string, std::string> result;
    std::stringstream ss(data);
    std::string item;
    while (std::getline(ss, item, '&')) {
        if (item.empty()) continue;
        size_t eq = item.find('=');
        if (eq == std::string::npos) {
            result[decodeUrl(item)] = "";
        } else {
            result[decodeUrl(item.substr(0, eq))] = decodeUrl(item.substr(eq + 1));
        }
    }
    return result;
}

static int getIntParam(const std::map<std::string, std::string>& m, const std::string& key, int fallback = 0) {
    auto it = m.find(key);
    if (it == m.end() || it->second.empty()) return fallback;
    try {
        return std::stoi(it->second);
    } catch (...) {
        return fallback;
    }
}

static std::string getStrParam(const std::map<std::string, std::string>& m, const std::string& key) {
    auto it = m.find(key);
    return it == m.end() ? "" : it->second;
}

static std::string escapeMsg(const std::string& s) {
    std::string out;
    out.reserve(s.size() + 8);
    for (unsigned char uc : s) {
        char c = static_cast<char>(uc);
        if (c == '"') out += "\\\"";
        else if (c == '\\') out += "\\\\";
        else if (c == '\n') out += "\\n";
        else if (c == '\r') out += "\\r";
        else if (c == '\t') out += "\\t";
        else if (uc < 0x20) continue;
        else out += c;
    }
    return out;
}

static bool loadFile(const std::string& path, std::string& content) {
    std::ifstream file(path, std::ios::binary);
    if (!file.is_open()) return false;
    std::ostringstream ss;
    ss << file.rdbuf();
    content = ss.str();
    return true;
}

static void sendHttp(int fd, const std::string& status, const std::string& contentType,
                     const std::string& body, const std::string& extraHeaders = "") {
    std::ostringstream res;
    res << "HTTP/1.1 " << status << "\r\n"
        << "Content-Type: " << contentType << "\r\n"
        << "Content-Length: " << body.size() << "\r\n"
        << "Cache-Control: no-cache\r\n"
        << extraHeaders
        << "Connection: close\r\n\r\n"
        << body;

    std::string raw = res.str();
    size_t sent = 0;
    while (sent < raw.size()) {
        ssize_t n = send(fd, raw.data() + sent, raw.size() - sent, 0);
        if (n <= 0) break;
        sent += static_cast<size_t>(n);
    }
}

static bool readRequest(int fd, std::string& method, std::string& target, std::string& body) {
    std::string raw;
    char buffer[4096];
    size_t headerEnd = std::string::npos;

    while (headerEnd == std::string::npos) {
        ssize_t n = recv(fd, buffer, sizeof(buffer), 0);
        if (n <= 0) return false;
        raw.append(buffer, static_cast<size_t>(n));
        headerEnd = raw.find("\r\n\r\n");
        if (raw.size() > 65536) return false;
    }

    std::string headers = raw.substr(0, headerEnd);
    body = raw.substr(headerEnd + 4);

    std::istringstream hs(headers);
    std::string firstLine;
    if (!std::getline(hs, firstLine)) return false;
    if (!firstLine.empty() && firstLine.back() == '\r') firstLine.pop_back();

    std::istringstream fl(firstLine);
    fl >> method >> target;

    size_t contentLen = 0;
    std::string line;
    while (std::getline(hs, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (toLowerText(line).rfind("content-length:", 0) == 0) {
            try {
                contentLen = std::stoul(line.substr(15));
            } catch (...) {
                contentLen = 0;
            }
        }
    }

    while (body.size() < contentLen) {
        ssize_t n = recv(fd, buffer, sizeof(buffer), 0);
        if (n <= 0) return false;
        body.append(buffer, static_cast<size_t>(n));
        if (body.size() > 65536) return false;
    }
    if (contentLen > 0 && body.size() > contentLen) {
        body.resize(contentLen);
    }

    return !method.empty() && !target.empty();
}

static std::string jsonReply(const ActionResult& r, const HospitalSystem& hospital,
                             bool reverseHistory, const std::string& search, int prioFilter) {
    std::ostringstream out;
    out << "{\"ok\":" << (r.ok ? "true" : "false")
        << ",\"message\":\"" << escapeMsg(r.message) << "\""
        << ",\"state\":" << hospital.buildStateJson(reverseHistory, search, prioFilter)
        << "}";
    return out.str();
}

int main(int argc, char* argv[]) {
    int port = 8080;
    if (argc > 1) {
        try {
            port = std::stoi(argv[1]);
        } catch (...) {
            port = 8080;
        }
    }

    struct sigaction sa{};
    sa.sa_handler = onSignal;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0; // Do not set SA_RESTART so accept() unblocks on signal
    sigaction(SIGINT, &sa, nullptr);
    sigaction(SIGTERM, &sa, nullptr);
    std::signal(SIGPIPE, SIG_IGN);

    HospitalSystem hospital("data/active_patients.txt", "data/treated_history.txt");

    listenFd = socket(AF_INET, SOCK_STREAM, 0);
    if (listenFd < 0) {
        std::cerr << "Error: could not create socket.\n";
        return 1;
    }

    int reuse = 1;
    setsockopt(listenFd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    addr.sin_port = htons(static_cast<uint16_t>(port));

    if (bind(listenFd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0 ||
        listen(listenFd, 16) < 0) {
        std::cerr << "Error: failed to bind/listen on port " << port << ".\n";
        close(listenFd);
        return 1;
    }

    std::cout << "Hospital Emergency Queue Server running at http://localhost:" << port << "\n"
              << std::flush;

    while (keepRunning) {
        sockaddr_in client{};
        socklen_t len = sizeof(client);
        int fd = accept(listenFd, reinterpret_cast<sockaddr*>(&client), &len);
        if (fd < 0) continue;

        timeval rcvTimeout{};
        rcvTimeout.tv_sec = 5;
        rcvTimeout.tv_usec = 0;
        setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &rcvTimeout, sizeof(rcvTimeout));

        std::string method, target, body;
        if (readRequest(fd, method, target, body)) {
            std::string path = target;
            std::string queryStr;
            size_t qPos = target.find('?');
            if (qPos != std::string::npos) {
                path = target.substr(0, qPos);
                queryStr = target.substr(qPos + 1);
            }

            auto q = parseParams(queryStr);
            auto b = parseParams(body);
            bool rev = (getStrParam(q, "reverse") == "1" || getStrParam(b, "reverse") == "1");
            std::string search = !getStrParam(q, "q").empty() ? getStrParam(q, "q") : getStrParam(b, "q");
            int pFilter = getIntParam(q, "priority", getIntParam(b, "filterPriority", 0));

            if (method == "GET" && (path == "/" || path == "/index.html")) {
                std::string html;
                if (loadFile("web/index.html", html))
                    sendHttp(fd, "200 OK", "text/html; charset=utf-8", html);
                else
                    sendHttp(fd, "404 Not Found", "text/plain", "Page not found");
            } else if (method == "GET" && (path == "/queue" || path == "/queue.html")) {
                std::string html;
                if (loadFile("web/queue.html", html))
                    sendHttp(fd, "200 OK", "text/html; charset=utf-8", html);
                else
                    sendHttp(fd, "404 Not Found", "text/plain", "Page not found");
            } else if (method == "GET" && (path == "/admit" || path == "/admit.html")) {
                std::string html;
                if (loadFile("web/admit.html", html))
                    sendHttp(fd, "200 OK", "text/html; charset=utf-8", html);
                else
                    sendHttp(fd, "404 Not Found", "text/plain", "Page not found");
            } else if (method == "GET" && (path == "/registration" || path == "/registration.html")) {
                std::string html;
                if (loadFile("web/registration.html", html))
                    sendHttp(fd, "200 OK", "text/html; charset=utf-8", html);
                else
                    sendHttp(fd, "404 Not Found", "text/plain", "Page not found");
            } else if (method == "GET" && (path == "/history" || path == "/history.html")) {
                std::string html;
                if (loadFile("web/history.html", html))
                    sendHttp(fd, "200 OK", "text/html; charset=utf-8", html);
                else
                    sendHttp(fd, "404 Not Found", "text/plain", "Page not found");
            } else if (method == "GET" && (path == "/cancelled" || path == "/cancelled.html")) {
                std::string html;
                if (loadFile("web/cancelled.html", html))
                    sendHttp(fd, "200 OK", "text/html; charset=utf-8", html);
                else
                    sendHttp(fd, "404 Not Found", "text/plain", "Page not found");
            } else if (method == "GET" && (path == "/doctors" || path == "/doctors.html")) {
                std::string html;
                if (loadFile("web/doctors.html", html))
                    sendHttp(fd, "200 OK", "text/html; charset=utf-8", html);
                else
                    sendHttp(fd, "404 Not Found", "text/plain", "Page not found");
            } else if (method == "GET" && (path == "/css/style.css" || path == "/style.css")) {
                std::string css;
                if (loadFile("web/css/style.css", css))
                    sendHttp(fd, "200 OK", "text/css; charset=utf-8", css);
                else
                    sendHttp(fd, "404 Not Found", "text/plain", "Stylesheet missing");
            } else if (method == "GET" && path == "/js/api.js") {
                std::string js;
                if (loadFile("web/js/api.js", js))
                    sendHttp(fd, "200 OK", "application/javascript; charset=utf-8", js);
                else
                    sendHttp(fd, "404 Not Found", "text/plain", "Script missing");
            } else if (method == "GET" && (path == "/js/app.js" || path == "/app.js")) {
                std::string js;
                if (loadFile("web/js/app.js", js))
                    sendHttp(fd, "200 OK", "application/javascript; charset=utf-8", js);
                else
                    sendHttp(fd, "404 Not Found", "text/plain", "Script missing");
            } else if (method == "GET" && path == "/api/state") {
                hospital.refreshSlaEscalations();
                sendHttp(fd, "200 OK", "application/json",
                         hospital.buildStateJson(rev, search, pFilter));
            } else if (method == "GET" && path == "/api/export") {
                std::string csv = hospital.exportHistoryCsv();
                sendHttp(fd, "200 OK", "text/csv; charset=utf-8", csv,
                         "Content-Disposition: attachment; filename=\"hospital_patients_report.csv\"\r\n");
            } else if (method == "POST" && path == "/api/emergency") {
                ActionResult r = hospital.admitEmergency(
                    getIntParam(b, "id"), getStrParam(b, "name"),
                    getIntParam(b, "age"), getStrParam(b, "condition"),
                    intToLevel(getIntParam(b, "priority", 4)));
                sendHttp(fd, "200 OK", "application/json", jsonReply(r, hospital, rev, search, pFilter));
            } else if (method == "POST" && path == "/api/registration") {
                ActionResult r = hospital.addToRegistration(
                    getIntParam(b, "id"), getStrParam(b, "name"),
                    getIntParam(b, "age"), getStrParam(b, "condition"),
                    intToLevel(getIntParam(b, "priority", 4)));
                sendHttp(fd, "200 OK", "application/json", jsonReply(r, hospital, rev, search, pFilter));
            } else if (method == "POST" && path == "/api/registration/process") {
                ActionResult r = hospital.processNextRegistration();
                sendHttp(fd, "200 OK", "application/json", jsonReply(r, hospital, rev, search, pFilter));
            } else if (method == "POST" && path == "/api/treat") {
                ActionResult r = hospital.treatNextPatient();
                sendHttp(fd, "200 OK", "application/json", jsonReply(r, hospital, rev, search, pFilter));
            } else if (method == "POST" && path == "/api/cancel") {
                ActionResult r = hospital.cancelPatient(getIntParam(b, "id"));
                sendHttp(fd, "200 OK", "application/json", jsonReply(r, hospital, rev, search, pFilter));
            } else if (method == "POST" && path == "/api/undo") {
                ActionResult r = hospital.restoreLastCancelled();
                sendHttp(fd, "200 OK", "application/json", jsonReply(r, hospital, rev, search, pFilter));
            } else if (method == "POST" && path == "/api/update") {
                ActionResult r = hospital.updateWaitingPatient(
                    getIntParam(b, "id"), getStrParam(b, "condition"),
                    intToLevel(getIntParam(b, "priority", 4)));
                sendHttp(fd, "200 OK", "application/json", jsonReply(r, hospital, rev, search, pFilter));
            } else if (method == "POST" && path == "/api/history/sort") {
                ActionResult r = hospital.sortHistory(getStrParam(b, "mode"));
                sendHttp(fd, "200 OK", "application/json", jsonReply(r, hospital, rev, search, pFilter));
            } else if (method == "POST" && path == "/api/doctors/add") {
                ActionResult r = hospital.addDoctor(
                    getIntParam(b, "id"), getStrParam(b, "name"),
                    getStrParam(b, "specialty"), getStrParam(b, "shift"));
                sendHttp(fd, "200 OK", "application/json", jsonReply(r, hospital, rev, search, pFilter));
            } else if (method == "POST" && path == "/api/doctors/remove") {
                ActionResult r = hospital.removeDoctor(getIntParam(b, "id"));
                sendHttp(fd, "200 OK", "application/json", jsonReply(r, hospital, rev, search, pFilter));
            } else if (method == "POST" && path == "/api/doctors/rotate") {
                ActionResult r = hospital.rotateDoctorShift();
                sendHttp(fd, "200 OK", "application/json", jsonReply(r, hospital, rev, search, pFilter));
            } else {
                sendHttp(fd, "404 Not Found", "application/json", "{\"ok\":false,\"message\":\"Not found\"}");
            }
        }
        close(fd);
    }

    hospital.saveToFiles();
    return 0;
}
