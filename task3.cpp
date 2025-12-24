#include <iostream>
#include <mutex>
#include <thread>
#include <vector>
#include <chrono>
#include <string>
#include <condition_variable>

using namespace std;

enum Priority { READERS, WRITERS };

class ReadersWritersTask {
private:
    int id;
    string type;
    static mutex resourceMutex;      // Защита вывода и общих переменных
    static condition_variable cv;
    
    static int activeReaders;        // Количество читающих в данный момент
    static int waitingWriters;       // Очередь писателей
    static bool writerActive;        // Флаг того, что писатель работает
    static int sharedData;           // Общий ресурс
    
    static Priority currentPriority; // Текущий режим приоритета

public:
    ReadersWritersTask(int id, string type) : id(id), type(type) {}

    // метод установки приоритета
    static void setPriority(Priority p) { currentPriority = p; }

    // метод для читателей
    void reader() {
        while (true) {
            {
                // Захват мьютекса
                unique_lock<mutex> lock(resourceMutex);
                // Если приоритет у писателей, читатель ждет, пока есть хоть один желающий писать
                cv.wait(lock, []() {

                    // Лямбда-функция - условие для продолжения работы читателя
                    if (currentPriority == WRITERS) {
                        // Если приоритет у писателей, читатель ждет, пока нет активных писателей и нет ожидающих писателей
                        return !writerActive && waitingWriters == 0;
                    }
                    return !writerActive;
                });
                activeReaders++;
            } // unique_lock автоматически освобождает мьютекс при выходе из блока


            // Секция чтения
            {
                lock_guard<mutex> lock(resourceMutex);
                cout << "[Читатель " << id << "] читает данные: " << sharedData << endl;
            } 
            // имитация времени чтения
            this_thread::sleep_for(chrono::milliseconds(1000));

            {
                lock_guard<mutex> lock(resourceMutex);
                activeReaders--;
                if (activeReaders == 0) cv.notify_all(); // Если больше нет активных читателей, уведомляем всех ожидающих
            }
            this_thread::sleep_for(chrono::milliseconds(2000)); // Отдых
        }
    }

    void writer() {
        while (true) { // писатель работает постоянно
            {
                unique_lock<mutex> lock(resourceMutex);
                waitingWriters++;
                
                // Писатель ждет, пока нет активных читателей и других писателей
                cv.wait(lock, []() { 
                    return activeReaders == 0 && !writerActive; 
                });
                
                waitingWriters--;
                writerActive = true;
            }

            // Секция записи
            {
                lock_guard<mutex> lock(resourceMutex);
                sharedData = rand() % 100;
                cout << " ==> [Писатель " << id << "] ОБНОВИЛ данные до: " << sharedData << endl;
            }
            this_thread::sleep_for(chrono::milliseconds(1500)); // время записи

            {
                lock_guard<mutex> lock(resourceMutex);
                writerActive = false;
                cv.notify_all();
            }
            this_thread::sleep_for(chrono::milliseconds(3000)); // Отдых
        }
    }
};

// Инициализация статических полей
mutex ReadersWritersTask::resourceMutex;
condition_variable ReadersWritersTask::cv;
int ReadersWritersTask::activeReaders = 0;
int ReadersWritersTask::waitingWriters = 0;
bool ReadersWritersTask::writerActive = false;
int ReadersWritersTask::sharedData = 0;
Priority ReadersWritersTask::currentPriority = READERS;

int main() {
    setlocale(LC_ALL, "Russian");
    
    int choice;
    cout << "Выберите приоритет (1 - Читатели, 2 - Писатели): ";
    cin >> choice;
    ReadersWritersTask::setPriority(choice == 2 ? WRITERS : READERS);

    vector<thread> threads;

    // Создаем 5 читателей
    for (int i = 1; i <= 5; i++) {
        threads.emplace_back(&ReadersWritersTask::reader, ReadersWritersTask(i, "Reader"));
    }

    // Создаем 2 писателей
    for (int i = 1; i <= 5; i++) {
        threads.emplace_back(&ReadersWritersTask::writer, ReadersWritersTask(i, "Writer"));
    }

    for (auto& t : threads) {
        t.join();
    }

    return 0;
}