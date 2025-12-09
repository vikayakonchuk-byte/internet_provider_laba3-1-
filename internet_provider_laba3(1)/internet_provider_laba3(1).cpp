#include <iostream>
#include <vector>
#include <memory>
#include <string>
#include <stdexcept>
#include <algorithm>
#include <limits>
#include <cwchar>
#include <locale>
using namespace std;
class ProviderException : public runtime_error {
public:
    ProviderException(const string& message) : runtime_error(message) {}
};
class ClientException : public ProviderException {
public:
    ClientException(const string& message) : ProviderException(message) {}
};
class IPricingStrategy {
public:
    virtual double calculateCost(double baseCost) const = 0;
    virtual ~IPricingStrategy() = default;
};
class StandardPricing : public IPricingStrategy {
public:
    double calculateCost(double baseCost) const override {
        if (baseCost < 0) {
            throw ProviderException("Базовая стоимость не может быть отрицательной");
        }
        return baseCost;
    }
};
class FixedDiscountPricing : public IPricingStrategy {
private:
    double discountAmount;
public:
    FixedDiscountPricing(double discount) : discountAmount(discount) {
        if (discount < 0) {
            throw ProviderException("Размер скидки не может быть отрицательным");
        }
    }
    double calculateCost(double baseCost) const override {
        if (baseCost < 0) {
            throw ProviderException("Базовая стоимость не может быть отрицательной");
        }
        double result = baseCost - discountAmount;
        return result > 0 ? result : 0;
    }
};
class PercentageDiscountPricing : public IPricingStrategy {
private:
    double discountPercent;
public:
    PercentageDiscountPricing(double percent) : discountPercent(percent) {
        if (percent < 0 || percent > 100) {
            throw ProviderException("Процент скидки должен быть от 0 до 100");
        }
    }
    double calculateCost(double baseCost) const override {
        if (baseCost < 0) {
            throw ProviderException("Базовая стоимость не может быть отрицательной");
        }
        return baseCost * (1 - discountPercent / 100);
    }
};
class IClient {
protected:
    wstring name;
    double baseServiceCost;
    unique_ptr<IPricingStrategy> pricingStrategy;
public:
    IClient(const wstring& clientName, double cost, unique_ptr<IPricingStrategy> strategy)
        : name(clientName), baseServiceCost(cost), pricingStrategy(move(strategy)) {
        if (clientName.empty()) {
            throw ClientException("Имя клиента не может быть пустым");
        }
        if (cost < 0 || cost > numeric_limits<double>::max()) {
            throw ClientException("Базовая стоимость услуг должна быть в допустимом диапазоне");
        }
    }
    virtual double calculateTotalCost() const {
        return pricingStrategy->calculateCost(baseServiceCost);
    }
    virtual void displayInfo() const = 0;
    virtual ~IClient() = default;
    wstring getName() const { return name; }
    double getBaseCost() const { return baseServiceCost; }
};
class RegularClient : public IClient {
public:
    RegularClient(const wstring& name, double cost, unique_ptr<IPricingStrategy> strategy = make_unique<StandardPricing>())
        : IClient(name, cost, move(strategy)) {
    }
    void displayInfo() const override {
        wcout << L"Обычный клиент: " << name << L", базовая стоимость: " << baseServiceCost << L", итого: " << calculateTotalCost() << endl;
    }
};
class VIPClient : public IClient {
private:
    wstring vipLevel;
public:
    VIPClient(const wstring& name, double cost, const wstring& level,
        unique_ptr<IPricingStrategy> strategy = make_unique<StandardPricing>())
        : IClient(name, cost, move(strategy)), vipLevel(level) {
        if (level.empty()) {
            throw ClientException("Уровень VIP не может быть пустым");
        }
    }
    void displayInfo() const override {
        wcout << L"VIP клиент: " << name << L" (уровень: " << vipLevel << L")" << L", базовая стоимость: " << baseServiceCost << L", итого: " << calculateTotalCost() << endl;
    }
};
class CorporateClient : public IClient {
private:
    wstring companyName;
public:
    CorporateClient(const wstring& name, double cost, const wstring& company, unique_ptr<IPricingStrategy> strategy = make_unique<StandardPricing>())
        : IClient(name, cost, move(strategy)), companyName(company) {
        if (company.empty()) {
            throw ClientException("Название компании не может быть пустым");
        }
    }
    void displayInfo() const override {
        wcout << L"Корпоративный клиент: " << name << L" (компания: " << companyName << L")" << L", базовая стоимость: " << baseServiceCost << L", итого: " << calculateTotalCost() << endl;
    }
};
class InternetProvider {
private:
    vector<unique_ptr<IClient>> clients;
    wstring providerName;
public:
    InternetProvider(const wstring& name) : providerName(name) {
        if (name.empty()) {
            throw ProviderException("Название провайдера не может быть пустым");
        }
    }
    void addClient(unique_ptr<IClient> client) {
        if (!client) {
            throw ProviderException("Нельзя добавить пустого клиента");
        }
        auto it = find_if(clients.begin(), clients.end(),
            [&](const auto& existingClient) {
                return existingClient->getName() == client->getName();
            });
        if (it != clients.end()) {
            throw ClientException("Клиент с таким именем уже существует");
        }
        clients.push_back(move(client));
        wcout << L"Клиент успешно добавлен!" << endl;
    }
    double calculateTotalRevenue() const {
        double total = 0;
        for (const auto& client : clients) {
            total += client->calculateTotalCost();
        }
        return total;
    }
    void displayAllClients() const {
        if (clients.empty()) {
            wcout << L"Нет зарегистрированных клиентов." << endl;
            return;
        }
        wcout << L"\n=== Список клиентов провайдера " << providerName << L" ===" << endl;
        for (const auto& client : clients) {
            client->displayInfo();
        }
    }
    size_t getClientCount() const {
        return clients.size();
    }
};
void showMenu() {
    wcout << L"\n=== Меню ===" << endl;
    wcout << L"1. Добавить клиента" << endl;
    wcout << L"2. Рассчитать общую выручку" << endl;
    wcout << L"3. Показать всех клиентов" << endl;
    wcout << L"4. Выход" << endl;
    wcout << L"Выберите команду: ";
}
double safeInputDouble(const wstring& prompt) {
    double value;
    while (true) {
        wcout << prompt;
        cin >> value;
        if (cin.fail()) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            wcout << L"Ошибка ввода! Пожалуйста, введите число: ";
            continue;
        }
        if (value < 0) {
            wcout << L"Ошибка: стоимость не может быть отрицательной. Попробуйте снова: ";
            continue;
        }
        if (value > numeric_limits<double>::max()) {
            wcout << L"Ошибка: число слишком большое. Попробуйте снова: ";
            continue;
        }
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        break;
    }
    return value;
}
void addClientInteractive(InternetProvider& provider) {
    try {
        int clientType;
        wstring name, vipLevel, companyName;
        double cost;
        int strategyType;
        double discountValue;
        wcout << L"\n=== Добавление нового клиента ===" << endl;
        wcout << L"Выберите тип клиента:" << endl;
        wcout << L"1. Обычный клиент" << endl;
        wcout << L"2. VIP клиент" << endl;
        wcout << L"3. Корпоративный клиент" << endl;
        wcout << L"Ваш выбор: ";
        cin >> clientType;
        if (cin.fail()) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            throw ClientException("Ошибка ввода: ожидалось числовое значение");
        }
        cin.ignore();
        wcout << L"Введите имя клиента: ";
        getline(wcin, name);
        cost = safeInputDouble(L"Введите базовую стоимость услуг (в рублях): ");
        wcout << L"Выберите стратегию ценообразования:" << endl;
        wcout << L"1. Стандартная цена" << endl;
        wcout << L"2. Фиксированная скидка" << endl;
        wcout << L"3. Процентная скидка" << endl;
        wcout << L"Ваш выбор: ";
        cin >> strategyType;
        if (cin.fail()) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            throw ClientException("Ошибка ввода: ожидалось числовое значение");
        }
        unique_ptr<IPricingStrategy> strategy;
        switch (strategyType) {
        case 1:
            strategy = make_unique<StandardPricing>();
            break;
        case 2:
            discountValue = safeInputDouble(L"Введите размер фиксированной скидки (в рублях): ");
            strategy = make_unique<FixedDiscountPricing>(discountValue);
            break;
        case 3:
            discountValue = safeInputDouble(L"Введите размер процентной скидки (в %): ");
            strategy = make_unique<PercentageDiscountPricing>(discountValue);
            break;
        default:
            throw ClientException("Неверный выбор стратегии");
        }
        cin.ignore();
        switch (clientType) {
        case 1:
            provider.addClient(make_unique<RegularClient>(name, cost, move(strategy)));
            break;
        case 2:
            wcout << L"Введите уровень VIP: ";
            getline(wcin, vipLevel);
            provider.addClient(make_unique<VIPClient>(name, cost, vipLevel, move(strategy)));
            break;
        case 3:
            wcout << L"Введите название компании: ";
            getline(wcin, companyName);
            provider.addClient(make_unique<CorporateClient>(name, cost, companyName, move(strategy)));
            break;
        default:
            throw ClientException("Неверный тип клиента");
        }
    }
    catch (const exception& e) {
        wcerr << L"Ошибка при добавлении клиента: " << e.what() << endl;
    }
}
int main() {
    system("chcp 1251");
    setlocale(LC_ALL, "");
    InternetProvider provider(L"Мегафон");
    int choice;
    wcout << L"=== Система управления клиентами интернет-провайдера ===" << endl;
    do {
        showMenu();
        cin >> choice;
        if (cin.fail()) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            wcout << L"Ошибка ввода! Пожалуйста, введите число от 1 до 4." << endl;
            continue;
        }
        cin.ignore();
        switch (choice) {
        case 1:
            addClientInteractive(provider);
            break;
        case 2:
            if (provider.getClientCount() == 0) {
                wcout << L"Нет клиентов для расчета выручки." << endl;
            }
            else {
                wcout << L"\n=== Расчет общей выручки ===" << endl;
                provider.displayAllClients();
                wcout << L"\nОбщая выручка провайдера: " << provider.calculateTotalRevenue() << L" рублей" << endl;
                wcout << L"Общее количество клиентов: " << provider.getClientCount() << endl;
            }
            break;
        case 3:
            provider.displayAllClients();
            break;
        case 4:
            wcout << L"Выход из программы..." << endl;
            break;
        default:
            wcout << L"Неверная команда! Пожалуйста, выберите от 1 до 4." << endl;
        }
    } while (choice != 4);
    return 0;
}