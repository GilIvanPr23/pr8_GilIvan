#include <iostream>
#include <Windows.h>

const int TRACK_LENGTH = 50;
const int MAX_TURTLES = 5;


struct TurtleData {
    int id;
    int position;
    bool finished;
    int finishOrder;
    DWORD lastUpdateTime;
};


TurtleData turtles[MAX_TURTLES];
int finishedCount = 0;
int winnerId = -1;
HANDLE finishEvent;


int RandomInt(int min, int max) {
    static DWORD seed = GetTickCount();
    seed = seed * 214013 + 2531011;
    return min + (seed % (max - min + 1));
}


DWORD WINAPI TurtleThread(LPVOID lpParam) {
    TurtleData* turtle = (TurtleData*)lpParam;

    std::cout << "Черепаха " << turtle->id << " стартовала!\n";

    while (turtle->position < TRACK_LENGTH) {
       
        int delay = 1000 + RandomInt(0, 2000);
        Sleep(delay);

        
        int step = RandomInt(0, 2);
        turtle->position += step;

        if (turtle->position > TRACK_LENGTH) {
            turtle->position = TRACK_LENGTH;
        }

       
        turtle->lastUpdateTime = GetTickCount();

        std::cout << "Черепаха " << turtle->id
            << " на позиции " << turtle->position
            << " (шаг: " << step << ")\n";

        
        if (turtle->position >= TRACK_LENGTH && !turtle->finished) {
            turtle->finished = true;

            
            InterlockedIncrement((LONG*)&finishedCount);
            turtle->finishOrder = finishedCount;

            if (finishedCount == 1) {
                winnerId = turtle->id;
                std::cout << "\n=== ЧЕРЕПАХА " << turtle->id << " ПОБЕДИЛА! ===\n\n";
            }
            else {
                std::cout << "Черепаха " << turtle->id
                    << " финишировала " << finishedCount << "-й!\n";
            }

            
            if (finishedCount == MAX_TURTLES) {
                SetEvent(finishEvent);
            }
        }
    }

    return 0;
}


void DisplayTrack() {
    std::cout << "\nТРАССА" << std::endl;

    for (int i = 0; i < MAX_TURTLES; i++) {
        std::cout << "Черепаха " << turtles[i].id << ": [";

        
        int progress = (turtles[i].position * 40) / TRACK_LENGTH;
        for (int j = 0; j < 40; j++) {
            if (j < progress) {
                std::cout << "=";
            }
            else if (j == progress && !turtles[i].finished) {
                std::cout << "T";
            }
            else {
                std::cout << ".";
            }
        }

        if (turtles[i].finished) {
            std::cout << "ФИНИШ" << turtles[i].finishOrder << "\n";
        }
        else {
            std::cout << "" << turtles[i].position << "/" << TRACK_LENGTH << "\n";
        }
    }

    std::cout << "==============\n" << std::endl;
}

int main() {
    setlocale(LC_ALL, "Russian");
    
    for (int i = 0; i < MAX_TURTLES; i++) {
        turtles[i].id = i + 1;
        turtles[i].position = 0;
        turtles[i].finished = false;
        turtles[i].finishOrder = 0;
        turtles[i].lastUpdateTime = GetTickCount();
    }

    
    finishEvent = CreateEvent(NULL, TRUE, FALSE, NULL);
    if (finishEvent == NULL) {
        std::cerr << "Ошибка создания события" << std::endl;
        return 1;
    }

    std::cout << "=== ГОНКА ЧЕРЕПАХ ===" << std::endl;
    std::cout << "Длина трассы: " << TRACK_LENGTH << std::endl;
    std::cout << "Количество черепах: " << MAX_TURTLES << std::endl;
    std::cout << "========================\n" << std::endl;

    
    HANDLE threads[MAX_TURTLES];
    DWORD threadIds[MAX_TURTLES];

    for (int i = 0; i < MAX_TURTLES; i++) {
        threads[i] = CreateThread(
            NULL,
            0,
            TurtleThread,
            &turtles[i],
            0,
            &threadIds[i]
        );

        if (threads[i] == NULL) {
            std::cerr << "Ошибка создания потока " << i + 1 << std::endl;

            
            for (int j = 0; j < i; j++) {
                TerminateThread(threads[j], 0);
                CloseHandle(threads[j]);
            }
            CloseHandle(finishEvent);
            return 1;
        }

        Sleep(50);
    }

    std::cout << "\nГОНКА НАЧАЛАСЬ\n" << std::endl;

    
    while (true) {
        
        if (WaitForSingleObject(finishEvent, 100) == WAIT_OBJECT_0) {
            break;
        }

        
        DisplayTrack();

        Sleep(2000); 
    }

    
    WaitForMultipleObjects(MAX_TURTLES, threads, TRUE, INFINITE);

    
    DisplayTrack();

    std::cout << "\nФИНАЛЬНЫЕ РЕЗУЛЬТАТЫ" << std::endl;
    std::cout << "ПОБЕДИТЕЛЬ: ЧЕРЕПАХА " << winnerId << "!" << std::endl;
    std::cout << "\nИтоговый зачет:" << std::endl;

    
    for (int order = 1; order <= MAX_TURTLES; order++) {
        for (int i = 0; i < MAX_TURTLES; i++) {
            if (turtles[i].finishOrder == order) {
                std::cout << order;
                if (order == 1) std::cout << " место (ПОБЕДА)";
                else if (order == 2) std::cout << " место";
                else if (order == 3) std::cout << " место";
                else std::cout << " место";
                std::cout << ": Черепаха " << turtles[i].id << std::endl;
                break;
            }
        }
    }

    
    for (int i = 0; i < MAX_TURTLES; i++) {
        CloseHandle(threads[i]);
    }
    CloseHandle(finishEvent);

}