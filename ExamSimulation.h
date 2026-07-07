#include <fstream>
#include <sstream>
#include <iostream>
#include <vector>
#include <string>
#include <tuple>
#include <queue>
#include <stack>
#include <algorithm>  

struct RoomInfo {
	int rows;  
	int cols;             
	int brokenSeatsCount;  
	std::vector<int> brokenSeats; 
};

struct LectorInfo {
	int arrivalMunute;                     
	int timeForCheck; 
};

// Структура за пристигането на студентите
struct StudentInfo {
	int time;
	int facultyNumber;
	int duration;
	int course;
};

// Структура за цялостния вход данни от файла
struct InputData {
	RoomInfo roomInfo;
	LectorInfo lectorInfo;
	std::vector<StudentInfo> studentsArraival;
};

enum SeatState {
	Broken,
	Free,
	Occupied
};

// Структура за запис за студент в залата
struct StudentRecord {
	int facultyNumber;
	int finishTime;
};

struct ExamResult
{
	int StudentFinushTime;
	int LectorFinichTime;
	std::stack<StudentRecord> stackResult;
};


