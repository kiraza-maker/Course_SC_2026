// KAA-2026
"use strict";

async function kaaMain() {
    const { default: kaa } = await import("./KAA2026Lib.cjs");

    async function f_zero() {
        return 0n;
    }

    async function f_sq(v_n) {
        const tmp_22 = kaa.mul(v_n, v_n, "4,13");
        return tmp_22;
    }

    async function f_pick(v_n, v_s) {
        let tmp_41;
        if (v_n !== 0n) {
            tmp_41 = v_s;
        } else {
            tmp_41 = "N";
        }
        return tmp_41;
    }

    async function f_main() {
        let v_n = 0n;
        let v_total = 0n;
        let v_name = "";
        let v_pref = "";
        let v_msg = "";
        v_n = await kaa.read("n", true, "17,10");
        v_name = await kaa.read("name", false, "18,10");
        v_pref = await kaa.read("pref", false, "19,10");
        const tmp_81 = kaa.add(v_n, 2n, "20,15");
        v_total = tmp_81;
        kaa.print(v_total);
        const tmp_89 = kaa.sub(v_n, 2n, "22,13");
        kaa.print(tmp_89);
        const tmp_95 = kaa.mul(3n, 4n, "23,16");
        const tmp_96 = kaa.add(2n, tmp_95, "23,13");
        kaa.print(tmp_96);
        const tmp_101 = kaa.add(2n, 3n, "24,14");
        const tmp_103 = kaa.mul(tmp_101, 4n, "24,18");
        kaa.print(tmp_103);
        const tmp_110 = kaa.div(-7n, 3n, "25,13");
        kaa.print(tmp_110);
        const tmp_116 = kaa.rem(-7n, 3n, "26,13");
        kaa.print(tmp_116);
        const tmp_122 = kaa.add(8n, 10n, "27,15");
        kaa.print(tmp_122);
        kaa.print(-16n);
        kaa.print(-2147483648n);
        const tmp_136 = await f_pick(1n, v_name);
        v_msg = tmp_136;
        kaa.print(v_msg);
        const tmp_147 = await f_pick(0n, v_name);
        kaa.print(tmp_147);
        const tmp_155 = kaa.cmp("A", "A");
        kaa.print(tmp_155);
        const tmp_163 = kaa.cmp(v_pref, v_name);
        kaa.print(tmp_163);
        const tmp_171 = kaa.cmp("b", v_pref);
        kaa.print(tmp_171);
        const tmp_178 = await f_sq(3n);
        const tmp_181 = kaa.pow(2n, 3n, "36,19");
        const tmp_182 = kaa.add(tmp_178, tmp_181, "36,17");
        kaa.print(tmp_182);
        let tmp_195;
        if (0n !== 0n) {
            const tmp_193 = kaa.div(1n, 0n, "37,16");
            tmp_195 = tmp_193;
        } else {
            tmp_195 = 7n;
        }
        kaa.print(tmp_195);
        let tmp_204;
        if (1n !== 0n) {
            tmp_204 = 8n;
        } else {
            const tmp_203 = kaa.div(1n, 0n, "38,20");
            tmp_204 = tmp_203;
        }
        kaa.print(tmp_204);
        let tmp_214;
        if (0n !== 0n) {
            tmp_214 = 4n;
        } else {
            let tmp_213;
            if (0n !== 0n) {
                tmp_213 = 5n;
            } else {
                tmp_213 = 6n;
            }
            tmp_214 = tmp_213;
        }
        kaa.print(tmp_214);
        kaa.print(v_name);
        const tmp_222 = await f_zero();
        return tmp_222;
    }

    await kaa.run(f_main);
}

kaaMain().catch(error => {
    console.error(error.message);
    process.exitCode = 1;
});
