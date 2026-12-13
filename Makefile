CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -Iinclude

CLI_TARGET = build/hospital_system
WEB_TARGET = build/hospital_web

all: $(CLI_TARGET) $(WEB_TARGET)

$(CLI_TARGET): src/main.cpp src/HospitalSystem.cpp include/Patient.h include/DataStructures.h include/HospitalSystem.h
	@mkdir -p build data
	$(CXX) $(CXXFLAGS) src/main.cpp src/HospitalSystem.cpp -o $(CLI_TARGET)

$(WEB_TARGET): src/server.cpp src/HospitalSystem.cpp include/Patient.h include/DataStructures.h include/HospitalSystem.h
	@mkdir -p build data
	$(CXX) $(CXXFLAGS) src/server.cpp src/HospitalSystem.cpp -o $(WEB_TARGET)

run: $(CLI_TARGET)
	./$(CLI_TARGET)

web: $(WEB_TARGET)
	./$(WEB_TARGET)

clean:
	rm -rf build/*

.PHONY: all run web clean
