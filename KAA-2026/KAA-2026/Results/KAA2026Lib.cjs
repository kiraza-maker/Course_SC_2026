"use strict";

const readline = require("node:readline");
let input;
let lines;

function fail(code, position, message) {
    throw new Error("KAA-" + code + " (" + position + "): " + message);
}

// В JS вычисления точны благодаря BigInt. Язык KAA допускает только 32-битные результаты.
function checked(value, position) {
    if (value < -2147483648n || value > 2147483647n)
        fail(802, position, "переполнение integer");
    return value;
}

function add(a, b, position) {
    return checked(a + b, position);
}

function sub(a, b, position) {
    return checked(a - b, position);
}

function mul(a, b, position) {
    return checked(a * b, position);
}

function div(a, b, position) {
    if (b === 0n) fail(801, position, "нулевой делитель");
    return checked(a / b, position);
}

function rem(a, b, position) {
    if (b === 0n) fail(801, position, "нулевой делитель");
    return a % b;
}

function cmp(a, b) {
    return a === b ? 0n : (a < b ? -1n : 1n);
}

function pow(base, exponent, position) {
    if (exponent < 0n)
        fail(803, position, "показатель степени должен быть неотрицательным");

    let value = 1n;
    while (exponent > 0n) {
        if (exponent % 2n === 1n)
            value = mul(value, base, position);
        exponent /= 2n;
        if (exponent > 0n)
            base = mul(base, base, position);
    }
    return value;
}

async function read(name, isInteger, position) {
    if (!input) {
        input = readline.createInterface({ input: process.stdin, crlfDelay: Infinity });
        lines = input[Symbol.asyncIterator]();
    }
    if (process.stdin.isTTY)
        process.stderr.write(name + ": ");

    const {value: text, done} = await lines.next();
    if (done)
        fail(804, position, "закончились входные данные");
    if (!isInteger) return text;
    if (!/^-?[0-9]+$/.test(text))
        fail(804, position, "ожидалось целое десятичное число");
    return checked(BigInt(text), position);
}

function print(value) {
    console.log(String(value));
}

async function run(main) {
    try {
        await main();
    } finally {
        if (input) input.close();
        input = lines = undefined;
    }
}

module.exports = { cmp, pow, add, sub, mul, div, rem, read, print, run };
