// Тесты парсера TemperatureCPP (без GUI, компилируются отдельно от .sln).
//
// Сборка и запуск из корня репозитория:
//   cmd /c "call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" >nul && cl /nologo /EHsc /utf-8 /Fe:%TEMP%\parser_tests.exe tests\parser_tests.cpp"
//   %TEMP%\parser_tests.exe
//
// Код выхода 0 = все проверки прошли, иначе assert падает с abort.

#include "../TemperatureCPP/parser.h"

#include <cassert>
#include <cmath>
#include <iostream>

static const double EPS = 1e-9;

static double eval(Parser& p, const std::string& expr, double t) {
    return p.compileRPN(p.shuntingYard(expr))(t);
}

static bool throws(Parser& p, const std::string& expr) {
    try {
        p.compileRPN(p.shuntingYard(expr));
        return false;
    }
    catch (const std::exception&) {
        return true;
    }
}

static bool near(double a, double b) {
    return std::fabs(a - b) < EPS;
}

int main() {
    Parser p;

    // --- Тригонометрия ---
    assert(near(eval(p, "sin(0)", 0.0), 0.0));
    assert(near(eval(p, "cos(0)", 0.0), 1.0));
    assert(near(eval(p, "sin(pi/2)", 0.0), 1.0));
    assert(near(eval(p, "tg(pi/4)", 0.0), 1.0));
    assert(near(eval(p, "ctg(pi/4)", 0.0), 1.0));
    assert(near(eval(p, "sin(t)", 0.5), std::sin(0.5)));
    assert(near(eval(p, "2*cos(t)", 0.0), 2.0));
    assert(near(eval(p, "cos(t)^2+sin(t)^2", 1.1), 1.0)); // тригонометрическое тождество
    assert(near(eval(p, "TG(PI/4)", 0.0), 1.0));          // регистр не важен (вход lowercasen)

    // --- Мат. константы ---
    assert(near(eval(p, "pi", 0.0), 3.141592653589793));
    assert(near(eval(p, "e", 0.0), 2.718281828459045));
    assert(near(eval(p, "2*e", 0.0), 2.0 * 2.718281828459045));
    assert(near(eval(p, "e^2", 0.0), std::exp(2.0)));
    assert(near(eval(p, "-pi", 0.0), -3.141592653589793));
    assert(near(eval(p, "pi*t", 2.0), 2.0 * 3.141592653589793));
    assert(near(eval(p, "ln(e)", 0.0), 1.0));

    // --- Экспоненциальная запись ---
    assert(near(eval(p, "1e-3", 0.0), 0.001));
    assert(near(eval(p, "1.5e+2", 0.0), 150.0));
    assert(near(eval(p, "2e3", 0.0), 2000.0));
    assert(near(eval(p, "1E2", 0.0), 100.0));
    assert(near(eval(p, "1e2*t", 3.0), 300.0));

    // --- Регрессии: существующее поведение ---
    // Дефольное значение поля c в GUI:
    assert(near(eval(p, "T^3*0 + T^2*0.00001 + T*0.003 + 10", 300.0), 11.8));
    // Хвостовая переменная t (раньше бросала "Неизвестный оператор"):
    assert(near(eval(p, "2*t", 5.0), 10.0));
    assert(near(eval(p, "t", 7.0), 7.0));
    assert(near(eval(p, "2+3*4", 0.0), 14.0));
    assert(near(eval(p, "sqrt(16)", 0.0), 4.0));
    assert(near(eval(p, "lg(1000)", 0.0), 3.0));
    // Существующее поведение приоритетов: унарный минус применяется до '^'
    assert(near(eval(p, "-t^2", 3.0), 9.0));

    // --- Некорректный ввод обязан бросать исключение ---
    assert(throws(p, ""));       // пустая строка
    assert(throws(p, "2t"));     // нет оператора между 2 и t
    assert(throws(p, "2e"));     // неполная экспонента после числа
    assert(throws(p, "1e"));     // неполная экспонента
    assert(throws(p, "1e+"));    // неполная экспонента
    assert(throws(p, "2 pi"));   // константа без оператора
    assert(throws(p, "sin t"));  // функция без '('
    assert(throws(p, "sin(0"));  // незакрытая скобка
    assert(throws(p, "(0))"));   // лишняя закрывающая скобка
    assert(throws(p, "2+"));     // висячий оператор
    assert(throws(p, "2*"));     // висячий оператор
    assert(throws(p, "p"));      // неизвестный символ

    std::cout << "ALL TESTS PASSED" << std::endl;
    return 0;
}
