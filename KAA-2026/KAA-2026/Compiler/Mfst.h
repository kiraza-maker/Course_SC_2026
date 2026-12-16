#pragma once
#include "GRB.h"
#include <stack>
#include <ostream>
#include <array>

#define MFST_DIAGN_NUMBER 3

namespace MFST
{
    using MFSTSTACK = std::vector<GRB::GRBALPHABET>;

    struct MfstState
    {
        short lenta_position = 0, nrule = -1, nrulechain = -1;
        MFSTSTACK st;
        MfstState() = default;
        MfstState(short pos, short rule, short chain, const MFSTSTACK& stack)
            : lenta_position(pos), nrule(rule), nrulechain(chain), st(stack) {}
    };

    class Mfst
    {
    public:
        enum RC_STEP { NS_OK, NS_NORULE, NS_NORULECHAIN, TS_OK, TS_NOK, LENTA_END };
        struct MfstDiagnosis
        {
            short lenta_position = -1;
            RC_STEP rc_step = TS_NOK;
            short nrule = -1, nrulechain = -1;
            int code = 600;
        };
        Mfst(const LT::LexTable&, const GRB::Greibach&, std::ostream&, std::ostream* = nullptr);
        bool start(std::size_t limit = 200000);
    private:
        const LT::LexTable& lex;
        const GRB::Greibach& grammar;
        std::ostream& log;
        std::ostream* console;
        std::vector<short> lenta;
        short lenta_position = 0, nrule = -1, nrulechain = -1;
        MFSTSTACK st;
        std::stack<MfstState> storestate;
        std::array<MfstDiagnosis, MFST_DIAGN_NUMBER> diagnosis{};
        std::vector<std::pair<short,short>> deduction;
        std::size_t tick = 0;
        std::string getCSt() const;
        std::string getCLenta(short pos, short count) const;
        std::string getDiagnosis(int index) const;
        bool savestate();
        bool reststate();
        bool push_chain(const GRB::Rule::Chain&);
        void savediagnosis(RC_STEP rc);
        void trace(const std::string& action);
        void printRules();
        RC_STEP step();
    };
    bool Analyze(const LT::LexTable&, std::ostream&, std::ostream* = nullptr);
}
