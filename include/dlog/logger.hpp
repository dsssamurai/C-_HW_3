#pragma once
#include <cstddef>
#include <iostream>
#include <iterator>
#include <memory>
#include <sstream>
#include <string>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>
#define DLOG_FMT(s) \
    [] { struct F_ { static constexpr std::string_view str() { return s; } }; return F_{}; }()

namespace dlog {

enum class Level { Debug = 0, Info = 1, Warn = 2, Error = 3 };

// число вхождений "{}" в строке
constexpr std::size_t countPlaceholders(std::string_view s){
    std::string_view substr = "{}";
    if(s.empty()){
        return 0;
    }

    std::size_t count = 0;
    auto pos = s.find(substr);
    while(pos != std::string_view::npos){
        count += 1;
        pos += 2;
        pos = s.find(substr, pos);
    }
    return count;
}

class RecordBase {
public:
    explicit RecordBase(Level level) : level_(level) {}
    virtual ~RecordBase() = default;
    Level level() const { return level_; }
    virtual std::string format() const = 0;   // готовая строка сообщения

private:
    Level level_;
};

template <typename T>
auto writeValue(std::ostream& os, const T& x, int) -> decltype(os << x, void()){
    os << x;
}

// Объявления для рекурсивных вызовов из перегрузки для пары.
template <typename T>
auto writeValue(std::ostream& os, const T& x, long) -> decltype(std::begin(x) != std::end(x), void());

template <typename T>
void writeValue(std::ostream& os, const T&, ...);

template <typename A, typename B>
void writeValue(std::ostream& os, const std::pair<A, B>& x, long){
    os << '(';
    writeValue(os, x.first, 0);
    os << ", ";
    writeValue(os, x.second, 0);
    os << ')';
}

template <typename T>
auto writeValue(std::ostream& os, const T& x, long) -> decltype(std::begin(x) != std::end(x), void()){
    os << '[';
    auto end = std::end(x);
    bool first = true;
    for(auto i = std::begin(x); i != end; ++i){
        if(!first){
            os << ", ";
        }
        writeValue(os, *i, 0);
        first = false;
    }

    os << ']';
}

template <typename T>
void writeValue(std::ostream& os, const T&, ...){
    os << "<?>";
}

template <typename Fmt, typename... Ts>
class Record : public RecordBase {
public:
    // конструктор: уровень и аргументы для args_ - реализовать
    template <typename... Us>
    Record(Level level, Us&&... values)
        : RecordBase(level), args_(std::forward<Us>(values)...){}

    std::string format() const override{
        std::ostringstream out;
        std::string_view remaining = Fmt::str();

        auto writeNext = [&](const auto& value){
            const auto pos = remaining.find("{}");
            out << remaining.substr(0, pos);
            writeValue(out, value, 0);
            remaining.remove_prefix(pos + 2);
        };

        std::apply([&](const auto&... values){
            (writeNext(values), ...);
        }, args_);

        out << remaining; //а можно это сделать еще как то по-другому, но не так, чтоб это было кучей кода?
        return out.str();//не скажу, что мне этот вариант не нравится, но че то как то... тяжелооо
    }     // реализовать

private:
    std::tuple<Ts...> args_;
};

class Sink {                                      // приёмник готовых строк
public:
    virtual ~Sink() = default;
    virtual void write(Level level, const std::string& message) = 0;
};

class ConsoleSink : public Sink {
    void write(Level level, const std::string& message) override{
        switch(level){
            case Level::Debug:
                std::cout << "[DEBUG] ";
                break;
            case Level::Info:
                std::cout << "[INFO] ";
                break;
            case Level::Warn:
                std::cout << "[WARN] ";
                break;
            case Level::Error:
                std::cout << "[ERROR] ";
                break;
        }
        std::cout << message << "\n";
    }
};          // печать в std::cout

class StringSink : public Sink {                  // накопление строк в памяти
public:
    const std::vector<std::string>& lines() const{
        return lines_;
    }

    void clear(){
        lines_.clear();
    }

    void write(Level level, const std::string& message) override{
        std::string prefix;
        switch(level){
            case Level::Debug:
                prefix = "[DEBUG] ";
                break;
            case Level::Info:
                prefix = "[INFO] ";
                break;
            case Level::Warn:
                prefix = "[WARN] ";
                break;
            case Level::Error:
                prefix = "[ERROR] ";
                break;
        }
        lines_.push_back(prefix + message);
    }

private:
    std::vector<std::string> lines_;
};

class Logger {
public:
    explicit Logger(std::unique_ptr<Sink> sink = std::make_unique<ConsoleSink>())
        : sink_(std::move(sink)){}

    void setLevel(Level level){
        minlevel = level;
    }

    void setSink(std::unique_ptr<Sink> sink){
        sink_ = std::move(sink);
    }

    std::size_t pending() const{
        return records_.size();
    }                  // число записей в очереди

    template <typename Fmt, typename... Args>
    void debug(Fmt fmt, Args&&... args){
        log(Level::Debug, fmt, std::forward<Args>(args)...);
    }

    template <typename Fmt, typename... Args>
    void info(Fmt fmt, Args&&... args){
        log(Level::Info, fmt, std::forward<Args>(args)...);
    }

    template <typename Fmt, typename... Args>
    void warn(Fmt fmt, Args&&... args){
        log(Level::Warn, fmt, std::forward<Args>(args)...);
    }

    template <typename Fmt, typename... Args>
    void error(Fmt fmt, Args&&... args){
        log(Level::Error, fmt, std::forward<Args>(args)...);
    }

    void flush(){
        for(const auto& elem : records_){
            sink_->write(elem->level(), elem->format());
        }
        records_.clear();
    }

private:
    template <typename Fmt, typename... Args>
    void log(Level level, Fmt, Args&&... args){
        static_assert(countPlaceholders(Fmt::str()) == sizeof...(Args),
                      "number of arguments does not match number of {} in format string");
        if(minlevel <= level){
            auto record = std::make_unique<Record<Fmt, std::decay_t<Args>...>>(
                level, std::forward<Args>(args)...);
            records_.push_back(std::move(record));
        }
    }

    std::vector<std::unique_ptr<RecordBase>> records_;
    Level minlevel = Level::Debug;
    std::unique_ptr<Sink> sink_;
};

struct log {
    static Logger& instance(){
        static Logger logger;
        return logger;
    }

    template <typename Fmt, typename... Args>
    static void debug(Fmt fmt, Args&&... args){
        log::instance().debug(fmt, std::forward<Args>(args)...);
    }

    template <typename Fmt, typename... Args>
    static void info(Fmt fmt, Args&&... args){
        log::instance().info(fmt, std::forward<Args>(args)...);
    }

    template <typename Fmt, typename... Args>
    static void warn(Fmt fmt, Args&&... args){
        log::instance().warn(fmt, std::forward<Args>(args)...);
    }

    template <typename Fmt, typename... Args>
    static void error(Fmt fmt, Args&&... args){
        log::instance().error(fmt, std::forward<Args>(args)...);
    }

    static void flush(){
        log::instance().flush();
    }
};

} // namespace dlog