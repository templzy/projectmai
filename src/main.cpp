#include <iostream>
#include <vector>
#include <random>
#include <iomanip>

using namespace std;

// Генерация случайного сообщения из 128 бит
vector<int> generate_message(mt19937& gen) {
    vector<int> msg(128);
    uniform_int_distribution<> dis(0, 1);
    for (int i = 0; i < 128; ++i) {
        msg[i] = dis(gen);
    }
    return msg;
}

// Универсальное восстановление бита по большинству
int majority_vote(const vector<int>& received_copies) {
    int ones_count = 0;
    for (int b : received_copies) {
        if (b == 1) ones_count++;
    }
    // Порог большинства: строго больше половины (для нечётных N: N / 2 + 1)
    return (ones_count > static_cast<int>(received_copies.size()) / 2) ? 1 : 0;
}

// Имитация передачи одного бита N раз через канал с вероятностью ошибки error_prob
int transmit_bit(int bit, double error_prob, int repeats, mt19937& gen) {
    bernoulli_distribution error(error_prob);
    vector<int> copies(repeats);
    for (int i = 0; i < repeats; ++i) {
        copies[i] = error(gen) ? (1 - bit) : bit;
    }
    return majority_vote(copies);
}

// Структура для накопления статистики по каждому методу
struct Stats {
    int clean_messages = 0;
    long long total_bit_errors = 0;
    long long total_transmitted = 0;
};

// Контрольная проверка функции восстановления по большинству без случайных ошибок
void run_control_examples() {
    cout <<  "=== Контрольные примеры восстановления бита по большинству ===\n";
    vector<vector<int» test_cases = {
        {1},                // 1 повтор: 1 -> 1
        {0},                // 1 повтор: 0 -> 0
        {0, 1, 1},          // 3 повтора (из условия): 011 -> 1
        {1, 0, 0},          // 3 повтора: 100 -> 0
        {0, 0, 0, 1, 0},    // 5 повторов (из условия): 00010 -> 0
        {1, 1, 0, 1, 0},    // 5 повторов: 11010 -> 1
        {0, 1, 0, 1, 1}     // 5 повторов: 01011 -> 1
    };

    for (const auto& tc : test_cases) {
        cout <<  "Принятая последовательность (" <<  tc.size() <<  " бит): ";
        for (int b : tc) cout <<  b;
        cout <<  " -> Восстановленный бит: " <<  majority_vote(tc) <<  "\n";
    }
    cout <<  "\n";
}

int main() {
    setlocale(LC_ALL, "Russian");
    
    // 1. Проверка мажоритарной логики на детерминированных примерах
    run_control_examples();

    // 2. Основное имитационное моделирование
    mt19937 gen(42); // Фиксированный seed для воспроизводимости
    vector<double> probs = {0.005, 0.02, 0.05};
    vector<int> repeat_modes = {1, 3, 5};
    const int experiments = 10000;
    const int msg_len = 128;

    cout <<  "=== Результаты моделирования (10 000 сообщений по 128 бит) ===\n";
    cout <<  "Вероятность | Метод | % без ошибок | Ср. ошибок (бит) | Передано бит\n";
    cout <<  "--------------------------------------------------------------------\n";

    for (double p : probs) {
        // Массив статистики для 3 методов (индексы соответствуют repeat_modes)
        vector<Stats> results(repeat_modes.size());

        for (int exp = 0; exp < experiments; ++exp) {
            // Генерируем ОДНО исходное сообщение на весь эксперимент
            vector<int> original = generate_message(gen);

            // Прогоняем это же сообщение через все три способа передачи
            for (size_t m = 0; m < repeat_modes.size(); ++m) {
                int repeats = repeat_modes[m];
                int bit_errors = 0;

                for (int i = 0; i < msg_len; ++i) {
                    int received_bit = transmit_bit(original[i], p, repeats, gen);
                    if (received_bit != original[i]) {
                        bit_errors++;
                    }
                }

                if (bit_errors == 0) {
                    results[m].clean_messages++;
                }
                results[m].total_bit_errors += bit_errors;
                results[m].total_transmitted += msg_len * repeats;
            }
        }

        // Вывод результатов для текущей вероятности ошибки
        for (size_t m = 0; m


< repeat_modes.size(); ++m) {
            double clean_percent = (double)results[m].clean_messages / experiments * 100.0;
            double avg_errors = (double)results[m].total_bit_errors / experiments;
            double avg_transmitted = (double)results[m].total_transmitted / experiments;

            cout <<  fixed <<  setprecision(3);
            cout <<  setw(10) << p * 100.0 << "% | "
                 <<  setw(4) << repeat_modes[m] << "x | "
                 <<  setw(11) << clean_percent << "% | "
                 <<  setw(16) << avg_errors << " | "
                 <<  setw(12) << (int)avg_transmitted << "\n";
        }
        cout << "--------------------------------------------------------------------\n";
    }

    return 0;
}
