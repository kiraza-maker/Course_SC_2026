#include "Mfst.h"
#include <sstream>
#include <iomanip>

namespace MFST
{
    using Chain = GRB::Rule::Chain;

    Mfst::Mfst(const LT::LexTable& table, const GRB::Greibach& gr,
        std::ostream& output, std::ostream* screen)
        : lex(table), grammar(gr), log(output), console(screen)
    {
        if (!lex.size ||
            lex.size > LT_MAXSIZE + 1 ||
            lex[lex.size - 1].terminal() != LEX_END)
            Error::Fail(1, {}, "некорректная входная лента");

        for (std::size_t i = 0; i + 1 < lex.size; ++i)
            lenta.push_back(Chain::T(lex[i].terminal()));

        lenta.push_back(grammar.stbottomT);
        st = { grammar.stbottomT, grammar.startN };
    }

    std::string Mfst::getCSt() const
    {
        std::string text;

        for (auto i = st.rbegin(); i != st.rend(); ++i)
            text += Chain::alphabet_to_char(*i);

        return text;
    }

    std::string Mfst::getCLenta(short pos, short count) const
    {
        std::string text;

        for (; pos < static_cast<short>(lenta.size()) && count > 0;
            ++pos, --count)
            text += Chain::name(lenta[pos]);

        if (pos < static_cast<short>(lenta.size()))
            text += "...";

        return text;
    }

    void Mfst::trace(const std::string& action)
    {
        std::ostringstream line;

        line << std::left << std::setw(4) << tick++ << ": "
             << std::setw(20) << action
             << std::setw(30) << getCLenta(lenta_position, 25)
             << getCSt() << '\n';

        log << line.str();

        if (console)
            *console << line.str();
    }

    bool Mfst::savestate()
    {
        storestate.emplace(lenta_position, nrule, nrulechain, st);

        trace("SAVESTATE: " + std::to_string(storestate.size()));

        return true;
    }

    bool Mfst::reststate()
    {
        if (storestate.empty())
            return false;

        auto& state = storestate.top();

        lenta_position = state.lenta_position;
        nrule = state.nrule;
        nrulechain = state.nrulechain;

        st.swap(state.st);
        storestate.pop();

        // В форме Грейбах на каждый прочитанный терминал приходится одно правило.
        deduction.resize(lenta_position);

        trace("RESSTATE");

        return true;
    }

    bool Mfst::push_chain(const Chain& chain)
    {
        for (short i = chain.size; i > 0; --i)
            st.push_back(chain.nt[i - 1]);

        return true;
    }

    void Mfst::savediagnosis(RC_STEP rc)
    {
        int code = nrule < 0 ? 600 : grammar.getRule(nrule).iderror;

        if (st.back() == Chain::N('N') &&
            (lenta[lenta_position] == LEX_BRACELET ||
                lenta[lenta_position] == grammar.stbottomT))
            code = 602;

        // Первый параметр входит в заголовок функции.
        if (st.back() == Chain::N('T') && lenta_position > 0 &&
            lenta[lenta_position - 1] == '(')
            code = 606;

        MfstDiagnosis item{ lenta_position, rc, nrule, nrulechain, code };

        for (auto& old : diagnosis)
        {
            if (old.lenta_position == item.lenta_position &&
                old.code == item.code)
                break;

            if (item.lenta_position > old.lenta_position)
                std::swap(item, old);
        }

        trace("NS_NORULECHAIN");
    }

    std::string Mfst::getDiagnosis(int index) const
    {
        const auto& d = diagnosis.at(index);

        return std::string(Error::geterror(d.code).message) + ", получено " +
            LT::Name(lex[d.lenta_position].terminal());
    }

    // Пропускаем один операнд при просмотре ленты. Его синтаксис проверит автомат.
    static int afterOperand(const std::vector<short>& tape, int pos)
    {
        const int end = static_cast<int>(tape.size()) - 1;
        if (pos >= end) return end;
        if (tape[pos] == '-' && tape[pos + 1] == LEX_LITERAL) return pos + 2;
        if (tape[pos] == LEX_ID && tape[pos + 1] == '(') ++pos;
        if (tape[pos] != '(') return pos + 1;

        int depth = 1;
        while (++pos < end)
        {
            if (tape[pos] == '(') ++depth;
            if (tape[pos] == ')' && --depth == 0) return pos + 1;
        }
        return end;
    }

    // После операнда выбираем продолжение только при наличии знака операции.
    static bool continuesExpression(short token)
    {
        return token == '+' || token == '-' || token == '*' ||
            token == '/' || token == '%' || token == '?';
    }

    Mfst::RC_STEP Mfst::step()
    {
        short top = st.back(), token = lenta[lenta_position];

        if (Chain::isT(top))
        {
            if (top != token)
                return TS_NOK;

            if (top == grammar.stbottomT)
                return LENTA_END;

            st.pop_back();
            ++lenta_position;

            trace("");

            nrulechain = -1;

            return TS_OK;
        }

        nrule = grammar.find(top);

        if (nrule < 0)
            return NS_NORULE;

        const auto& rule = grammar.getRule(nrule);

        Chain chain;

        short first = static_cast<short>(nrulechain + 1);

        nrulechain = rule.getNextChain(token, chain, first);

        if (nrulechain < 0) return NS_NORULECHAIN;

        bool save = false;
        if (top == Chain::N('E'))
        {
            const bool call = token == LEX_ID && lenta[lenta_position + 1] == '(';
            const int next = afterOperand(lenta, lenta_position);
            const bool more = continuesExpression(lenta[next]);

            // У имени возможны две формы: переменная или вызов функции.
            while ((chain.size > 1 && chain.nt[1] == Chain::N('C')) != call ||
                   (chain.nt.back() == Chain::N('G')) != more)
            {
                nrulechain = rule.getNextChain(token, chain, static_cast<short>(nrulechain + 1));
                if (nrulechain < 0) return NS_NORULECHAIN;
            }
        }
        else
        {
            Chain alternative;
            save = rule.getNextChain(token, alternative, static_cast<short>(nrulechain + 1)) >= 0;
        }

        trace(rule.getCRule(nrulechain));
        if (save) savestate();
        st.pop_back();
        push_chain(chain);
        trace("");

        deduction.emplace_back(nrule, nrulechain);


        return NS_OK;
    }

    void Mfst::printRules()
    {
        log << "ДЕРЕВО РАЗБОРА (правила в порядке обхода)\n";

        std::vector<int> depth{ 0 };

        for (auto choice : deduction)
        {
            const auto& rule = grammar.getRule(choice.first);
            const auto& chain = rule.chains[choice.second];

            int d = depth.back();

            depth.pop_back();

            log << std::string(d * 2, ' ')
                << rule.getCRule(choice.second)
                << " [" << choice.second << "]\n";

            for (short j = 1; j < chain.size; ++j)
                depth.push_back(d + 1);
        }
    }

    bool Mfst::start(std::size_t limit)
    {
        const char* heading = "Шаг : Правило             Входная лента                 Стек\n";
        log << heading;
        if (console) *console << heading;

        while (tick < limit)
        {
            RC_STEP rc = step();

            if (rc == LENTA_END)
            {
                trace("LENTA_END");
                printRules();

                return true;
            }

            if (rc == NS_OK || rc == TS_OK)
                continue;

            savediagnosis(rc);

            if (reststate())
                continue;

            for (int i = 0;
                i < MFST_DIAGN_NUMBER && diagnosis[i].lenta_position >= 0;
                ++i)
                log << "Лента " << diagnosis[i].lenta_position
                << " | " << getDiagnosis(i) << '\n';

            Error::Fail(
                diagnosis[0].code,
                lex[diagnosis[0].lenta_position].position(),
                getDiagnosis(0)
            );
        }

        Error::Fail(
            605,
            lex[lenta_position].position(),
            "превышен лимит шагов разбора"
        );
    }

    bool Analyze(const LT::LexTable& table, std::ostream& log,
        std::ostream* console)
    {
        Mfst automaton(table, GRB::getGreibach(), log, console);

        return automaton.start();
    }
}
