#include <iostream>
#include <limits>
#include <random>
#include <string>
#include <utility>
#include <vector>

std::pair<int, int> countBullsAndCows(const std::string& secret, const std::string& guess) {
    int bulls = 0;
    int cows = 0;
    for (int i = 0; i < 4; ++i) {
        if (secret[i] == guess[i]) {
            ++bulls;
        } else if (secret.find(guess[i]) != std::string::npos) {
            ++cows;
        }
    }
    return {bulls, cows};
}

bool isValidNumber(const std::string& s) {
    if (s.size() != 4) return false;
    for (int i = 0; i < 4; ++i) {
        if (s[i] < '0' || s[i] > '9') return false;
        for (int j = 0; j < i; ++j) {
            if (s[i] == s[j]) return false;
        }
    }
    return true;
}

std::vector<std::string> generateAllCandidates() {
    std::vector<std::string> candidates;
    candidates.reserve(5040);

    for (char a = '0'; a <= '9'; ++a) {
        for (char b = '0'; b <= '9'; ++b) {
            if (b == a) continue;
            for (char c = '0'; c <= '9'; ++c) {
                if (c == a || c == b) continue;
                for (char d = '0'; d <= '9'; ++d) {
                    if (d == a || d == b || d == c) continue;
                    candidates.push_back({a, b, c, d});
                }
            }
        }
    }
    return candidates;
}

std::vector<std::string> filterCandidates(const std::vector<std::string>& candidates,
                                          const std::string& guess,
                                          int bulls,
                                          int cows) {
    std::vector<std::string> next;
    next.reserve(candidates.size());
    for (const auto& cand : candidates) {
        if (countBullsAndCows(cand, guess) == std::make_pair(bulls, cows)) {
            next.push_back(cand);
        }
    }
    return next;
}

void clearBadInput() {
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
}

bool readPlayerGuess(std::string& guess) {
    while (true) {
        std::cout << "Ваш вариант: ";
        if (!(std::cin >> guess)) {
            if (std::cin.eof()) return false;
            clearBadInput();
            continue;
        }
        if (isValidNumber(guess)) return true;
        std::cout << "Ошибка: введите ровно 4 неповторяющиеся цифры (например, 0427).\n";
    }
}

bool readBullsAndCows(int& bulls, int& cows) {
    while (true) {
        std::cout << "Быки и коровы (через пробел): ";
        if (!(std::cin >> bulls >> cows)) {
            if (std::cin.eof()) return false;
            clearBadInput();
            std::cout << "Ошибка: введите два целых числа.\n";
            continue;
        }
        if (bulls >= 0 && cows >= 0 && bulls + cows <= 4 && !(bulls == 3 && cows == 1)) {
            return true;
        }
        std::cout << "Некорректная комбинация быков и коров. Повторите ввод.\n";
    }
}

void playPlayerGuesses(std::mt19937& rng) {
    const auto candidates = generateAllCandidates();
    std::uniform_int_distribution<size_t> dist(0, candidates.size() - 1);
    const std::string secret = candidates[dist(rng)];

    std::cout << "\n--- Режим 1: Игрок угадывает ---\n";
    std::cout << "Компьютер загадал 4-значное число с неповторяющимися цифрами.\n\n";

    int attempts = 0;
    while (true) {
        ++attempts;
        std::cout << "Попытка #" << attempts << '\n';

        std::string guess;
        if (!readPlayerGuess(guess)) return;

        const auto [bulls, cows] = countBullsAndCows(secret, guess);
        std::cout << "Быков: " << bulls << ", коров: " << cows << "\n\n";

        if (bulls == 4) {
            std::cout << "Победа! Вы угадали число " << secret
                      << " за " << attempts << " попыток.\n\n";
            return;
        }
    }
}

void playComputerGuesses(std::mt19937& rng) {
    auto candidates = generateAllCandidates();

    std::cout << "\n--- Режим 2: Компьютер угадывает ---\n";
    std::cout << "Загадайте 4-значное число с неповторяющимися цифрами "
                 "(допускается ведущий ноль).\n\n";

    int attempts = 0;
    while (!candidates.empty()) {
        ++attempts;
        std::uniform_int_distribution<size_t> dist(0, candidates.size() - 1);
        const std::string guess = candidates[dist(rng)];

        std::cout << "Попытка #" << attempts << " (осталось вариантов: "
                  << candidates.size() << "): " << guess << '\n';

        int bulls = 0;
        int cows = 0;
        if (!readBullsAndCows(bulls, cows)) return;

        if (bulls == 4) {
            std::cout << "\nКомпьютер угадал ваше число " << guess
                      << " за " << attempts << " попыток!\n\n";
            return;
        }

        candidates = filterCandidates(candidates, guess, bulls, cows);
        std::cout << '\n';
    }

    std::cout << "Подходящих вариантов не осталось - проверьте ответы на предыдущих ходах.\n\n";
}

void playPlayerVsComputer(std::mt19937& rng) {
    auto candidates = generateAllCandidates();
    std::uniform_int_distribution<size_t> initDist(0, candidates.size() - 1);
    const std::string computerSecret = candidates[initDist(rng)];

    std::cout << "\n--- Режим 3: Игрок против компьютера ---\n";
    std::cout << "Загадайте своё число из 4 неповторяющихся цифр. Компьютер загадал своё.\n\n";

    int round = 0;
    while (!candidates.empty()) {
        ++round;
        std::cout << "=== Раунд #" << round << " ===\n";

        std::string playerGuess;
        if (!readPlayerGuess(playerGuess)) return;

        const auto [playerBulls, playerCows] = countBullsAndCows(computerSecret, playerGuess);
        std::cout << "Ваш результат: быков - " << playerBulls
                  << ", коров - " << playerCows << '\n';
        const bool playerWon = (playerBulls == 4);

        std::uniform_int_distribution<size_t> stepDist(0, candidates.size() - 1);
        const std::string compGuess = candidates[stepDist(rng)];
        std::cout << "Вариант компьютера (осталось кандидатов: " << candidates.size()
                  << "): " << compGuess << '\n';

        int compBulls = 0;
        int compCows = 0;
        if (!readBullsAndCows(compBulls, compCows)) return;
        const bool compWon = (compBulls == 4);

        if (playerWon && compWon) {
            std::cout << "\nНичья! Оба угадали числа за " << round << " раундов!\n\n";
            return;
        }
        if (playerWon) {
            std::cout << "\nВы победили! Число компьютера " << computerSecret
                      << " угадано за " << round << " раундов!\n\n";
            return;
        }
        if (compWon) {
            std::cout << "\nКомпьютер победил за " << round << " раундов! "
                      << "Его число было: " << computerSecret << "\n\n";
            return;
        }

        candidates = filterCandidates(candidates, compGuess, compBulls, compCows);
        std::cout << '\n';
    }

    std::cout << "У компьютера не осталось подходящих вариантов - вероятно, была ошибка в ответах.\n\n";
}

int main() {
    std::mt19937 rng(std::random_device{}());

    while (true) {
        std::cout << "==============================\n";
        std::cout << "        БЫКИ И КОРОВЫ         \n";
        std::cout << "==============================\n";
        std::cout << "1. Игрок угадывает\n";
        std::cout << "2. Компьютер угадывает\n";
        std::cout << "3. Игрок против компьютера\n";
        std::cout << "0. Выход\n";
        std::cout << "Выберите режим: ";

        int choice = -1;
        if (!(std::cin >> choice)) {
            if (std::cin.eof()) break;
            clearBadInput();
            std::cout << "Некорректный ввод.\n\n";
            continue;
        }

        switch (choice) {
            case 1:
                playPlayerGuesses(rng);
                break;
            case 2:
                playComputerGuesses(rng);
                break;
            case 3:
                playPlayerVsComputer(rng);
                break;
            case 0:
                return 0;
            default:
                std::cout << "Нет такого пункта меню.\n\n";
                break;
        }
    }
    return 0;
}
