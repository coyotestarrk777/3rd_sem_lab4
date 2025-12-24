#include <iostream>
#include <thread>
#include <vector>
#include <string>
#include <chrono>
#include <mutex>
#include <cmath>
#include <random>
#include <limits>
#include <iomanip>

using namespace std;
using namespace chrono;

// Структура для географических координат
struct Point {
    double longitude; // долгота
    double latitude;  // широта
    int id;           // для идентификации точки

    void print() const {
        cout << "ID: " << id << " (" << fixed << setprecision(6) 
             << longitude << ", " << latitude << ")";
    }
};

// Структура для передачи данных в потоки
struct ThreadData {
    const vector<Point>* allPoints; // указатель на все точки
    Point target;
    int startIdx;
    int endIdx;
    Point bestPoint;
    double minDistance;
};

// Функция расчета расстояния между двумя точками (Евклидово)
double calculateDistance(const Point& p1, const Point& p2) {
    double dx = p2.longitude - p1.longitude;
    double dy = p2.latitude - p1.latitude;
    return sqrt(dx * dx + dy * dy);
}

// Функция, которую выполняет каждый поток
void findNearestPart(ThreadData& data) {
    double localMin = numeric_limits<double>::max();
    Point localBest = {0, 0, -1};

    for (int i = data.startIdx; i < data.endIdx; i++) {
        double dist = calculateDistance((*data.allPoints)[i], data.target);
        if (dist < localMin) {
            localMin = dist;
            localBest = (*data.allPoints)[i];
        }
    }
    data.minDistance = localMin;
    data.bestPoint = localBest;
}

int main() {
    setlocale(LC_ALL, "Russian");
    
    int n;
    cout << "Введите количество точек для генерации: ";
    cin >> n;

    // Генерация случайных точек
    vector<Point> points;
    random_device rd;
    mt19937 gen(rd());
    uniform_real_distribution<> dis(-180.0, 180.0);

    for (int i = 0; i < n; i++) {
        points.push_back({dis(gen), dis(gen), i + 1});
    }

    // Точка Т, к которой ищем ближайшую
    Point target = {0.0, 0.0, 0};
    cout << "Точка T: (0.000000, 0.000000)" << endl;

    int numThreads;
    cout << "Введите количество потоков: ";
    cin >> numThreads;
    if (numThreads < 1) numThreads = 1;
    if (numThreads > n) numThreads = n; // избегаем пустых потоков

    // ============================
    // 1. Однопоточная обработка
    // ============================
    auto startSingle = high_resolution_clock::now();

    double singleMinDist = numeric_limits<double>::max();
    Point singleBestPoint;

    for (int i = 0; i < n; i++) {
        double dist = calculateDistance(points[i], target);
        if (dist < singleMinDist) {
            singleMinDist = dist;
            singleBestPoint = points[i];
        }
    }

    auto endSingle = high_resolution_clock::now();
    duration<double, micro> durationSingle = endSingle - startSingle;

    // ============================
    // 2. Многопоточная обработка
    // ============================
    auto startMulti = high_resolution_clock::now();
    
    vector<thread> threads;
    vector<ThreadData> tData(numThreads);
    int chunkSize = n / numThreads;

    for (int i = 0; i < numThreads; i++) {
        tData[i].allPoints = &points;
        tData[i].target = target;
        tData[i].startIdx = i * chunkSize;
        tData[i].endIdx = (i == numThreads - 1) ? n : (i + 1) * chunkSize;
        threads.emplace_back(findNearestPart, ref(tData[i]));
    }

    double globalMinDist = numeric_limits<double>::max();
    Point globalBestPoint;

    for (int i = 0; i < numThreads; i++) {
        threads[i].join();
        if (tData[i].minDistance < globalMinDist) {
            globalMinDist = tData[i].minDistance;
            globalBestPoint = tData[i].bestPoint;
        }
    }

    auto endMulti = high_resolution_clock::now();
    duration<double, micro> durationMulti = endMulti - startMulti;// ============================
    // 3. Вывод результатов
    // ============================
    cout << "\n" << string(50, '=') << endl;
    cout << "РЕЗУЛЬТАТ ОБРАБОТКИ:" << endl;
    cout << "Ближайшая точка: ";
    singleBestPoint.print();
    cout << "\nРасстояние до точки T: " << fixed << setprecision(6) << singleMinDist << endl;

    // Проверка корректности
    if (singleBestPoint.id != globalBestPoint.id) {
        cout << "\n[ПРЕДУПРЕЖДЕНИЕ] Однопоточный и многопоточный результаты НЕ СОВПАДАЮТ!" << endl;
    }

    cout << "\nВРЕМЯ ВЫПОЛНЕНИЯ:" << endl;
    cout << "Однопоточно: " << durationSingle.count() << " мкс" << endl;
    cout << "Многопоточно: " << durationMulti.count() << " мкс" << endl;

    if (durationMulti.count() > 0) {
        double speedup = durationSingle.count() / durationMulti.count();
        cout << "Ускорение: " << fixed << setprecision(2) << speedup << "x" << endl;
    }

    cout << string(50, '=') << endl;

    return 0;
}