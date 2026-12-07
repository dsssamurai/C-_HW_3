#include <array>
#include <list>
#include <map>
#include <set>
#include "dlog/logger.hpp"

struct Opaque {};

struct Range3 {
    int data[3] = {4, 5, 6};
    const int* begin() const { return data; }
    const int* end() const { return data + 3; }
};

struct Named {
    std::vector<int> v{1, 2};
    auto begin() const { return v.begin(); }
    auto end() const { return v.end(); }
    friend std::ostream& operator<<(std::ostream& os, const Named&) { return os << "Named"; }
};

int main(){
    std::cout << "Логгер" << "\n";
    dlog::Logger logger;
    logger.debug(DLOG_FMT("Номер запроса = {}"), 17);
    logger.info(DLOG_FMT("Логгер готов"));

    std::cout << "Размер до: " << logger.pending() << '\n';
    logger.flush();
    std::cout << "Размер после: " << logger.pending() << '\n';

    std::cout << "Установка уровня warn" << "\n";
    logger.setLevel(dlog::Level::Warn);
    logger.info(DLOG_FMT("фильтруемое сообщение"));
    logger.warn(DLOG_FMT("проверяем соединение"));
    logger.flush();

    std::cout << "Выводы" << "\n";
    using dlog::log;
    std::string user = "alice";
    log::info(DLOG_FMT("user {} logged in"), user);
    log::warn(DLOG_FMT("disk usage {}%"), 93);
    log::debug(DLOG_FMT("Номера = {}"), std::vector<int>{1, 2, 3});   // доп. задание
    log::flush();

    std::cout << "Примеры из таблицы" << "\n";
    auto sink = std::make_unique<dlog::StringSink>();
    const auto* result = sink.get();
    dlog::Logger examples(std::move(sink));

    examples.info(DLOG_FMT("Вектор = {}"), std::vector<int>{1, 2, 3});
    examples.info(DLOG_FMT("{}"), std::string("text"));
    examples.info(DLOG_FMT("{}"), std::vector<std::vector<int>>{{1, 2}, {3}});
    examples.info(DLOG_FMT("{}"), std::map<int, std::string>{{1, "a"}, {2, "b"}});
    examples.info(DLOG_FMT("{}"), std::set<double>{2.5, 1.5});
    examples.info(DLOG_FMT("{}"), std::list<std::pair<int, int>>{{1, 2}});
    examples.info(DLOG_FMT("{}"), std::array<int, 2>{7, 8});
    examples.info(DLOG_FMT("{}"), std::vector<int>{});
    examples.info(DLOG_FMT("{}"), Opaque{});
    examples.info(DLOG_FMT("{}"), std::vector<Opaque>(2));
    examples.info(DLOG_FMT("{}"), Range3{});
    examples.info(DLOG_FMT("{}"), Named{});
    examples.info(DLOG_FMT("{}"), "литерал");
    examples.flush();

    for(const auto& line : result->lines()){
        std::cout << line << '\n';
    }
}