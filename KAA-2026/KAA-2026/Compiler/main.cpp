#include <exception>
#include <iostream>
#include <vector>
#include "Platform.h"
#include "Mfst.h"
#include "PolishNotation.h"
#include "Error.h"
#include "Parm.h"
#include "Log.h"
#include "In.h"
#include "LT.h"
#include "IT.h"
#include "LexAnalyzer.h"
#include "Semantic.h"
#include "Generator.h"
#include "Out.h"

static void Report(const Error::ERROR_& error, std::ofstream& log, std::ofstream& tree)
{
    std::cerr << Error::Format(error) << '\n';
    if (log.is_open()) Log::WriteError(log, error);
    if (tree.is_open()) Log::WriteError(tree, error);
}

static int Compile(int argc, wchar_t* argv[])
{
    std::ofstream log, tree;
    try
    {
        const auto parm = Parm::getparm(argc, argv);
        const auto library = Out::ResolveLibrary(parm);
        log = Log::getlog(parm.log);
        Log::WriteLog(log);
        Log::WriteParm(log, parm);
        tree = Log::getlog(parm.tree);

        const auto in = In::getin(parm.in);
        Log::WriteIn(log, in);
        Out::WriteSource(parm.out, in);

        auto lt = LT::Create(LT_MAXSIZE);
        auto it = IT::Create(TI_MAXSIZE);
        std::vector<Error::ERROR_> errors;
        log << "---- Лексический анализ ----\n";
        LA::Analyze(in, lt, it, errors);
        Log::WriteCompactLT(log, lt);

        if (!errors.empty())
        {
            Log::WriteIdTable(log, it, lt.size);
            for (const auto& error : errors) Report(error, log, tree);
            return 1;
        }

        // При ошибке сохраняем таблицу, сформированную к моменту отказа.
        try
        {
            MFST::Analyze(lt, tree, parm.trace ? &std::cout : nullptr);
            Sem::Analyze(lt, it);
        }
        catch (const Error::ERROR_&)
        {
            Log::WriteIdTable(log, it, lt.size);
            throw;
        }

        Log::WriteIdTable(log, it, lt.size);
        if (parm.rpn) Log::WriteLexTable(log, lt);
        Polish::out = parm.rpn ? &log : nullptr;
        Polish::console = parm.rpn ? &std::cout : nullptr;
        const int expressions = Polish::PolishAll(lt, it);
        Polish::out = nullptr;
        Polish::console = nullptr;

        if (parm.rpn)
        {
            log << "\nТАБЛИЦА ПОСЛЕ ПРЕОБРАЗОВАНИЯ В ПОЛИЗ (~ - заполнитель)\n";
            Log::WriteLexTable(log, lt);
        }
        const auto javascript = Gen::JavaScript(lt, it);
        tree.flush();
        log.flush();
        if (!tree || !log) throw ERROR_THROW(112);

        const auto bytes = Out::WriteJavaScript(javascript, parm.js, library);
        log << "Выражений обработано: " << expressions << '\n'
            << "Библиотека выполнения: KAA2026Lib.cjs\n"
            << "Успешная трансляция. JavaScript, байт: " << bytes << '\n';
        log.flush();
        if (!log) throw ERROR_THROW(112);
        std::cout << "KAA-2026: JavaScript создан\n";
        return 0;
    }
    catch (const Error::ERROR_& e)
    {
        Report(e, log, tree);
    }
    catch (const std::exception&)
    {
        Report(Error::geterror(1), log, tree);
    }
    return 1;
}

int wmain(int argc, wchar_t* argv[])
{
    const UINT previous = GetConsoleOutputCP();
    if (previous) SetConsoleOutputCP(1251);

    const int result = Compile(argc, argv);
    std::cout.flush();
    std::cerr.flush();
    if (previous) SetConsoleOutputCP(previous);
    return result;
}
