#include "ExamSimulation.h"

InputData readInputData(const std::string& filename) {
	InputData inputData;
	std::ifstream file(filename);

	if (!file.is_open()) {
		std::cout << "Unable to open file";
	}

	std::string line;
	// Четене на първия ред размери на залата, време на лектора, време за проверка
	std::getline(file, line);
	std::istringstream streemLine(line);
	streemLine >> inputData.roomInfo.cols >> inputData.roomInfo.rows >> inputData.lectorInfo.arrivalMunute >> inputData.lectorInfo.timeForCheck;

	// Четене на броя счупени седалки
	std::getline(file, line);
	streemLine = std::istringstream(line);
	streemLine >> inputData.roomInfo.brokenSeatsCount;

	// Четене на индексите на счупените седалки
	if (inputData.roomInfo.brokenSeatsCount > 0) {
		std::getline(file, line);
		streemLine = std::istringstream(line);
		int seatIndex;
		while (streemLine >> seatIndex) {
			inputData.roomInfo.brokenSeats.push_back(seatIndex);
		}
	}

	// Четене на събитията
	while (std::getline(file, line)) {
		if (line == "end") break;

		streemLine = std::istringstream(line);
		std::string eventType;
		streemLine >> eventType;

		if (eventType == "enter") {
			StudentInfo studentInfo;
			streemLine >> studentInfo.time >> studentInfo.facultyNumber >> studentInfo.duration >> studentInfo.course;
			inputData.studentsArraival.push_back(studentInfo);
		}
	}

	file.close();
	return inputData;
}

struct RoomConfiguration {
	int rows;
	int cols;
	int capacity = 0;
	std::vector<std::vector<SeatState>> layout;

	RoomConfiguration(int rows, int cols) : rows(rows), cols(cols), layout(rows, std::vector<SeatState>(cols, SeatState::Free)) {}

	void markSeatsAsBroken(int index)
	{
		if (index > cols * rows)
		{
			return;
		}
		int r = index / cols;
		int c = index % cols;
		layout[r][c] = SeatState::Broken;
	}

	void fillOccupiedSeats(int startRow, int startCols)
	{
		capacity = 0;

		for (int i = startRow; i < rows; i += 2)
		{
			for (int j = startCols; j < cols; j += 2)
			{
				if (layout[i][j] != SeatState::Broken)
				{
					layout[i][j] = SeatState::Occupied;
				}
			}
		}

		for (int i = 0; i < rows; i++)
		{
			for (int j = 0; j < cols; j++)
			{
				if ((layout[i][j] == SeatState::Free) &&
					(i > 0 && j > 0 && (layout[i - 1][j - 1] != SeatState::Occupied)) &&
					(i == 0 || (layout[i - 1][j] != SeatState::Occupied)) &&
					(j == 0 || (layout[i][j - 1] != SeatState::Occupied)) &&
					(i < rows - 1 && j < cols - 1 && (layout[i + 1][j + 1] != SeatState::Occupied)) &&
					(i == rows - 1 || (layout[i + 1][j] != SeatState::Occupied)) &&
					(j == cols - 1 || (layout[i][j + 1] != SeatState::Occupied)))

				{
					layout[i][j] = SeatState::Occupied;
				}
			}
		}

		for (int i = 0; i < rows; i++)
		{
			for (int j = 0; j < cols; j++)
			{
				if (layout[i][j] == SeatState::Occupied)
				{
					capacity++;
				}
			}
		}

	}

	void PrintRoomConfiguratoin(std::ostream& ostreem)
	{
		ostreem << std::endl;
		for (int i = 0; i < rows; i++)
		{
			for (int j = 0; j < cols; j++)
			{

				if (layout[i][j] == SeatState::Occupied)
				{
					ostreem << "O";
				}
				else if (layout[i][j] == SeatState::Free)
				{
					ostreem << "F";
				}
				else
				{
					ostreem << "B";
				}
			}
			ostreem << std::endl;
		}
	}
};

// обвивка за queue с приоритетна функционалност
struct StudentQueueWrapper
{
private:
	std::queue<StudentInfo> queue;

public:
	// oпашка с приоритет
	void enqueue(const StudentInfo& student) {

		if (queue.empty()) {
			queue.push(student);
			return;
		}

		std::queue<StudentInfo> tempQueue;
		bool inserted = false;

		while (!queue.empty()) {
			const StudentInfo& current = queue.front();

			if (!inserted && (student.course == 2 && student.course < current.course))
			{
				tempQueue.push(student);
				inserted = true;
			}

			tempQueue.push(current);
			queue.pop();
		}

		if (!inserted) {
			tempQueue.push(student);
		}

		queue = std::move(tempQueue);
	}

	StudentInfo dequeue() {
		StudentInfo frontStudent = queue.front();
		queue.pop();
		return frontStudent;
	}

	bool isEmpty() const {
		return queue.empty();
	}

	int size() const {
		return queue.size();
	}
};


// Структура за залата
struct ExamRoom {
	int capacity;
	std::vector<StudentRecord> students;

	ExamRoom(int maxCapacity) : capacity(maxCapacity) {}

	bool addStudent(int facultyNumber, int finishTime) {
		if (students.size() < capacity) {
			students.push_back({ facultyNumber, finishTime });
			return true;
		}
		else {
			return false;
		}
	}

	int minTime()
	{
		int minTime = std::min_element(students.begin(), students.end(),
			[](const StudentRecord& a, const StudentRecord& b) {
				return a.finishTime < b.finishTime;
			})->finishTime;

		return minTime;
	}
	// Премахване на студенти с минимално време
	std::vector<StudentRecord> removeStudentWithMinTime() {
		std::vector<StudentRecord> result;

		if (students.empty()) {
			return result;
		}

		// Намираме минималното време за приключване на изпита на студент в залата
		int minTime = std::min_element(students.begin(), students.end(),
			[](const StudentRecord& a, const StudentRecord& b) {
				return a.finishTime < b.finishTime;
			})->finishTime;

		// Събираме всички студенти с това минимално време
		for (const auto& student : students) {
			if (student.finishTime == minTime) {
				result.push_back(student);
			}
		}

		// Премахваме всички студенти с това минимално време
		students.erase(
			std::remove_if(students.begin(), students.end(),
				[minTime](const StudentRecord& student) {
					return student.finishTime == minTime;
				}),
			students.end());

		return result;
	}
};


// функция която процессва изпита
ExamResult ProcessExam(InputData inputData, int roomCapacity)
{

	ExamResult examResult;

	int GlobalTime = 0;
	int LectorTakanTo = 0;
	int LectorStartToWork = 0;
	bool LectorIsActive = false;

	// 1. Опапка с вдодните данне
	std::queue<StudentInfo> studentArrivalData;
	for (StudentInfo studentInfo : inputData.studentsArraival)
	{
		studentArrivalData.push(studentInfo);
	}

	// 2. Приоритизирана опашка, за студентите пред залата
	StudentQueueWrapper studentQueue;

	// 3. обект wrapper с приоретизирана опаша за студентите в залата
	ExamRoom examRoom(roomCapacity);

	// 4. Stack за непроверените работи
	std::stack<StudentRecord> unckeckExdam;

	// 5. Stack за проверените работи
	std::stack<StudentRecord> readyExdam;

	// procesing students exam
	while (!studentArrivalData.empty() || !studentQueue.isEmpty() || !examRoom.students.empty())
	{
		// полълване на студентската опашка / попълваме само тези които са пристугнали до този мемент (GlobalTime)
		while (!studentArrivalData.empty() && studentArrivalData.front().time <= GlobalTime)
		{
			StudentInfo studentInfo = studentArrivalData.front();
			studentArrivalData.pop();
			studentQueue.enqueue(studentInfo);
		}

		// запълваме свободни места в залата / докато иам места или докато има студенти на опашката
		while (!studentQueue.isEmpty() && examRoom.capacity > examRoom.students.size())
		{
			StudentInfo studentInfo = studentQueue.dequeue();
			examRoom.addStudent(studentInfo.facultyNumber, studentInfo.duration + GlobalTime);
		}

		// изчисляваме GlobalTime 
		int nextStudentTimeArrival = studentArrivalData.empty() ? examRoom.minTime() : studentArrivalData.front().time;
		int mixFinishTimeForWorkingStudent = examRoom.students.size() == 0 ? GlobalTime : examRoom.minTime();
		int maxCurrentTime = std::min(nextStudentTimeArrival, mixFinishTimeForWorkingStudent);

		GlobalTime = maxCurrentTime;

		// предаваме работите които са ориключили в това време 
		if (maxCurrentTime == mixFinishTimeForWorkingStudent)
		{
			std::vector<StudentRecord> studentFinishedExam = examRoom.removeStudentWithMinTime();

			// update unchecket to checked exam 
			if (!LectorIsActive && GlobalTime >= inputData.lectorInfo.arrivalMunute)
			{
				LectorIsActive = true;
				LectorTakanTo = GlobalTime + studentFinishedExam.size() * inputData.lectorInfo.timeForCheck;
				LectorStartToWork = GlobalTime;
			}
			else if (LectorIsActive && (GlobalTime - LectorStartToWork) > 0)
			{
				int lectorTimeInterval = GlobalTime - LectorStartToWork;
				int checkedCount = lectorTimeInterval / inputData.lectorInfo.timeForCheck;
				int count = 1;
				while (count <= checkedCount && !unckeckExdam.empty())
				{
					StudentRecord studentRecord = unckeckExdam.top();
					studentRecord.finishTime = LectorStartToWork + count * inputData.lectorInfo.timeForCheck;
					readyExdam.push(studentRecord);
					unckeckExdam.pop();
					count++;
				}

				bool holdExamInHands = !unckeckExdam.empty() && lectorTimeInterval % inputData.lectorInfo.timeForCheck != 0;
				if (holdExamInHands)
				{
					StudentRecord studentRecord = unckeckExdam.top();
					studentRecord.finishTime = LectorStartToWork + (checkedCount + 1) * inputData.lectorInfo.timeForCheck;
					readyExdam.push(studentRecord);
					unckeckExdam.pop();
					LectorStartToWork = LectorStartToWork + (checkedCount + 1) * inputData.lectorInfo.timeForCheck;
				}
				else
				{
					if (!unckeckExdam.empty())
					{
						LectorStartToWork = LectorStartToWork + (checkedCount)*inputData.lectorInfo.timeForCheck;
					}
					else
					{
						LectorStartToWork = GlobalTime;
					}

				}

			}

			// оставяне за проверка
			for (StudentRecord studentRecord : studentFinishedExam)
			{
				unckeckExdam.push(studentRecord);
			}
		}
	}

	examResult.StudentFinushTime = GlobalTime;
	// update rest of unchecket to checked exam when all studen finish exam
	int count = 1;
	while (!unckeckExdam.empty())
	{
		StudentRecord studentRecord = unckeckExdam.top();
		studentRecord.finishTime = LectorStartToWork + count * inputData.lectorInfo.timeForCheck;
		readyExdam.push(studentRecord);
		unckeckExdam.pop();
		count++;
	}

	examResult.LectorFinichTime = readyExdam.top().finishTime;
	examResult.stackResult = readyExdam;

	return examResult;
}

RoomConfiguration CenerateOptimalRoomConfiguratin(InputData& inputData)
{
	RoomConfiguration optimal(inputData.roomInfo.cols, inputData.roomInfo.rows);

	for (int i = 0; i <= 1; i++)
	{
		for (int j = 0; i <= 1; i++)
		{
			RoomConfiguration roomConfiguratn(inputData.roomInfo.cols, inputData.roomInfo.rows);
			for (int index : inputData.roomInfo.brokenSeats)
			{
				roomConfiguratn.markSeatsAsBroken(index);
			}
			roomConfiguratn.fillOccupiedSeats(i, j);
			if (optimal.capacity < roomConfiguratn.capacity)
			{
				optimal = roomConfiguratn;
			}
		}
	}

	return optimal;
}


int main() {

	// четене на данйитре от фаула в структура InputData
	InputData inputData = readInputData("input.txt");
	RoomConfiguration optimalRoomConfiguration = CenerateOptimalRoomConfiguratin(inputData);
	
	std::cout << std::endl;
	
	// принтиране на оптималната (или една от оптималните ) конфигурацци на места в залата
	optimalRoomConfiguration.PrintRoomConfiguratoin(std::cout);

	std::cout << std::endl;

	// процесване на изпита
	ExamResult examResult = ProcessExam(inputData, optimalRoomConfiguration.capacity);

	// разпечатван ена резултатите 
	while(!examResult.stackResult.empty())
	{
		StudentRecord studentRecord = examResult.stackResult.top();
		examResult.stackResult.pop();
		std::cout << studentRecord.facultyNumber  << std::endl;
	}

	std::cout << std::endl;

	int finishTimeInMunute = 8 * 60 + examResult.LectorFinichTime;

	int hours =  finishTimeInMunute / 60;
	int mins = finishTimeInMunute % 60;
	
	std::cout << "Finish time: " << hours << ":" << (mins < 10 ? "0" : "") << mins << std::endl;

	std::cin;
	
	return 0;
}


