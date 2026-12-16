// node check.cjs [--stage=0..6] [путь к компилятору]
// Для каждого прогона создаётся отдельный временный каталог.
const fs = require('node:fs'), path = require('node:path'), os = require('node:os');
const {spawnSync} = require('node:child_process');
const assert = require('node:assert/strict');
const root = path.dirname(__dirname);
const args = process.argv.slice(2);
const stage = args[0]?.startsWith('--stage=') ? Number(args.shift().slice(8)) : null;
if (stage !== null) assert(Number.isInteger(stage) && stage >= 0 && stage <= 6, 'Этап от 0 до 6');
const exe = path.resolve(args[0] || path.join(root,'Debug/KAA-2026.exe'));
if (!fs.statSync(exe, {throwIfNoEntry:false})?.isFile()) {
    console.error('Нет компилятора ' + exe + '. Соберите KAA-2026.sln для x86.');
    process.exit(1);
}
const tmp = fs.mkdtempSync(path.join(os.tmpdir(),'KAA-'));
// Компилятор работает с Windows-1251, а Node.js — с UTF-8.
const cp = new TextDecoder('windows-1251');
const utf = new TextDecoder('utf-8', {fatal:true});
function read(file) {
    const decoder = /\.(log|kaa|cpp)$/i.test(file) || /^(log|tree)\.txt$/i.test(path.basename(file)) ? cp : utf;
    return decoder.decode(fs.readFileSync(file)).replace(/\r/g,'');
}
const alphabet = cp.decode(Uint8Array.from({length:256},(_,i)=>i));
function sourceBytes(text) {
    if (Buffer.isBuffer(text)) return text;
    if (/^[\x00-\x7f]*$/.test(text)) return Buffer.from(text);
    return Buffer.from(Array.from(text,ch=>{
        const byte = alphabet.indexOf(ch);
        assert(byte>=0 && byte!==0x98,'В Windows-1251 нет символа '+ch);
        return byte;
    }));
}
const codes = new Set();
let count = 0;
function run(file,args=[],input=''){
    const r=spawnSync(file,args,{cwd:tmp,input,timeout:30000,maxBuffer:16000000});
    if(r.error) throw r.error;
    assert.equal(r.signal,null);
    const decoder = file===process.execPath ? utf : cp;
    const out = decoder.decode(r.stdout).replace(/\r/g,'');
    const err = decoder.decode(r.stderr).replace(/\r/g,'');
    assert.doesNotMatch(err,/Sanitizer|runtime error:|RangeError|SyntaxError/);
    return {code:r.status,out,err};
}
function pass(name,detail=''){
    ++count;
    console.log('PASS', name,detail);
}
function reject(name,r,code,msg=''){
    assert.equal(r.code,1,name+' '+r.err);
    assert.match(r.err,new RegExp('^KAA-'+code+'\\b'),name+' '+r.err);
    assert(r.err.includes(msg),name+' '+r.err);
    codes.add(code);
    pass(name,r.err.trim().split('\n')[0]);
}
function translate(input,options=[]){
    const src='вход с пробелами.kaa';
    const bytes = sourceBytes(input);
    fs.writeFileSync(path.join(tmp,src),bytes);
    const output=path.join(tmp,'test.js');
    fs.rmSync(output,{force:true});
    const result = run(exe,['-in:'+src,'-out:test.js','-log:test.log',...options]);
    assert.equal(fs.existsSync(output),result.code===0,'Неверное состояние test.js');
    assert.deepEqual(fs.readFileSync(path.join(tmp,src)),bytes,'Изменён входной файл');
    return result;
}
function execute(input,stdin='',options=[]){
    const r=translate(input,options);
    assert.equal(r.code,0,r.err);
    assert.deepEqual(fs.readFileSync(path.join(tmp,lib)),library);
    return run(process.execPath,['test.js'],stdin);
}
function success(name,r,expected){
    assert.equal(r.code,0,name+' '+r.err);
    assert.equal(r.out,expected.endsWith('\n') ? expected : expected+'\n',name);
    assert.equal(r.err,'',name);
    pass(name);
}
let library;
const lib = 'KAA2026Lib.cjs';
const selected = n => stage === null || stage === n;
function group(n,title) {
    console.log('\n['+n+'] '+title);
}
try {
    const libraryPath = path.join(path.dirname(exe),lib);
    library = fs.readFileSync(path.join(root,'Compiler',lib));
    assert.deepEqual(fs.readFileSync(libraryPath),library,'Пересоберите проект для обновления библиотеки');
    const cases = require('./cases.json');
    const titles = ["Параметры запуска", "Чтение исходника", "Лексика", "Синтаксис", "Семантика", "Польская запись", "Генерация и библиотека"];
    for (let n=1; n<=6; ++n) {
        if (!selected(n)) continue;
        group(n,titles[n]);
        const tests = cases.filter(test=>test.stage===n);
        const dir = 'ШАГ'+n+' '+titles[n];
        const files = fs.readdirSync(path.join(__dirname,dir)).filter(f=>f.endsWith('.kaa')).sort();
        assert.deepEqual(tests.map(t=>t.file),files.map(f=>dir+'/'+f),'Список тестов '+dir);
        if(n===6) tests.unshift({file:'../control.kaa',id:'control',error:0});
        for (const test of tests) {
            const input=fs.readFileSync(path.join(__dirname,test.file));
            const name=path.basename(test.file,'.kaa'), code=test.error;
            if(code>0 && code<800){reject(name,translate(input),code);continue;}
            if(n===5){
                const result=execute(input,'',['-rpn']);
                const postfix=read(path.join(tmp,'test.log')).split('\n')
                    .filter(line=>line.startsWith('ПОЛИЗ: ')).map(line=>line.slice(7).trim());
                assert.deepEqual(postfix,test.postfix,name);
                success(name,result,test.output);
                continue;
            }
            const result=execute(input,({control:'5\nAlice\nA\n',cp1251:'Привет\n',804:'abc\n'})[test.id]||'');
            const expected=read(test.id==='control' ? path.join(root,'Results','control-run.txt') :
                path.join(root,'Results','Ожидаемый вывод',name+'.txt'));
            if(code>=800){
                reject(name,result,code);
                assert.equal(result.err,expected);
            } else success(name,result,expected);
        }
    }
    if (selected(3)) {
        // Проверяем 48 выражений и все 12 цепочек E.
        const alternatives=new Set();
        for(const atom of ['-2','pow(2,3)','x','010',"'Я'",'(1+2)']){
            for(const tail of ['','*3','+1','*3+1','?1:0','*3?1:0','+1?1:0','*3+1?1:0']){
                const result=translate('main{declare integer x; print '+atom+tail+'; return 0;};');
                if(atom==="'Я'" && tail) assert.match(result.err,/KAA-701/);
                else assert.equal(result.code,0,result.err);
                const tree=read(path.join(tmp,'tree.txt')).split('ДЕРЕВО РАЗБОРА')[1];
                assert(tree,atom+tail);
                alternatives.add(tree.match(/E->(\S+)/)[1]);
            }
        }
        assert.deepEqual(alternatives,new Set(['-L','iC','i','l','c','(ER'].flatMap(x=>[x,x+'G'])));
        pass('48 выражений, все 12 цепочек E');
        const bad=translate('main{print (3+1;return 0;};');
        assert.equal(bad.code,1);
        for (const file of ['test.log','tree.txt']) {
            const report=read(path.join(tmp,file));
            assert(report.includes('Ошибка 613:') && report.includes('строка 1, позиция 16'));
        }
        pass('позиция синтаксической ошибки в протоколах');
    }
    if (selected(0)) {
        group(0,titles[0]);
        fs.writeFileSync(path.join(tmp,'x.kaa'),'main { return 0; };');
        const src='-in:x.kaa';
        for (const [label,code,...args] of [
            ['missing-in',100],['unknown',104,'-bad'],['duplicate',104,src,src],
            ['empty',104,'-in:'],['double-trace',104,src,'-trace','-trace'],
            ['double-rpn',104,src,'-rpn','-rpn'],['in-out',104,src,'-out:./x.kaa'],
            ['in-log',104,src,'-log:x.kaa'],['out-log',104,src,'-log:y','-out:y'],
            ['missing-file',110,'-in:missing.kaa'],['log-dir',112,src,'-log:absent/test.log'],
            ['js-dir',114,src,'-out:absent/test.js'],['js-is-directory',114,src,'-out:.']
        ]) reject(label,run(exe,args),code);
        assert.equal(read(path.join(tmp,'x.kaa')),'main { return 0; };');
        assert.equal(run(exe,[src]).code,0);
        assert(fs.existsSync(path.join(tmp,'program.js')));
        assert(!read(path.join(tmp,'log.txt')).includes('ПОЛИЗ:'));
        const compact = read(path.join(tmp,'log.txt'));
        assert(compact.includes('01 m{rl;};'));
        assert(!compact.includes('SAVESTATE') && !compact.includes('ДЕРЕВО РАЗБОРА'));
        assert(read(path.join(tmp,'tree.txt')).includes('LENTA_END'));
        assert.equal(read(path.join(tmp,'out.txt')),'main { return 0; };|');
        pass('defaults');
        for (const file of ['out.txt','tree.txt','log.txt','program.js']) {
            const saved=fs.readFileSync(path.join(tmp,file));
            reject('защита входного файла '+file,run(exe,['-in:'+file]),104);
            assert.deepEqual(fs.readFileSync(path.join(tmp,file)),saved);
        }
        reject('совпадение дерева и журнала',run(exe,[src,'-log:tree.txt']),104);
        reject('совпадение отчёта и журнала',run(exe,[src,'-log:y.txt','-out:y.txt']),104);
        reject('повторное задание JS',run(exe,[src,'-out:a.js','-js:b.js']),104);
        assert.equal(run(exe,[src,'-out:source.txt','-js:custom.js','-log:custom.log']).code,0);
        assert.equal(read(path.join(tmp,'source.txt')),'main { return 0; };|');
        assert.equal(read(path.join(tmp,'custom.js')),read(path.join(tmp,'program.js')));
        pass('собственные имена файлов');
        reject('duplicate-out',run(exe,[src,'-out:a.js','-out:b.log']),104);
    }
    if (selected(1)) {
        group(1,'Кодировка и границы файла');
        for (const [encoding,mark] of [['utf8',[239,187,191]],['utf16le',[255,254]],['utf16be',[254,255]]]) {
            const marked = Buffer.concat([Buffer.from(mark),Buffer.from('main{return 0;};')]);
            reject('bom-'+encoding,translate(marked),111,'Windows-1251');
        }
        reject('undefined-byte',translate(Buffer.concat([
            Buffer.from("main{print '"),Buffer.from([0x98]),Buffer.from("';return 0;};")
        ])),111,'(1,13)');
        reject('two-letters',translate("main{print 'ЯЁ';return 0;};"),122);
        reject('utf8-letter',translate(Buffer.from("main{print 'Я';return 0;};",'utf8')),122);
        reject('letter-column',translate("main{print 'ё';@return 0;};"),111,'(1,16)');
        success('cp1251-crlf',execute("main {\r\nprint 'Я';return 0;};"),'Я');
        const log = read(path.join(tmp,'test.log'));
        assert(log.includes('вход с пробелами.kaa'));
        assert(log.includes("'Я'"));
        assert(log.includes('Успешная трансляция. JavaScript, байт: '+fs.statSync(path.join(tmp,'test.js')).size+'\n'));
        assert(read(path.join(tmp,'test.js')).includes('"Я"'));
        pass('log-1251-js-utf8');
        const trace = translate("main{print cmp('Ё','Ё');return 0;};",['-trace','-rpn']);
        assert.equal(trace.code,0,trace.err);
        for (const text of [trace.out,read(path.join(tmp,'test.log'))]) {
            assert.equal(text.includes('Шаг '),text===trace.out);
            assert(text.includes("ПОЛИЗ: 'Ё' 'Ё' cmp/2"));
        }
        pass('russian-trace');
        const spaced = " \tmain  {\r\n\n  print   ' ';\n\tprint 'Я';\t \nprint '|';\n return 0;\n}; ";
        assert.equal(translate(spaced).code,0);
        assert.equal(read(path.join(tmp,'out.txt')),"main {|print ' ';|print 'Я';|print '|';|return 0;|};|");
        pass('пробелы и символы в out.txt');
        // Все определённые символы верхней половины кодовой страницы.
        const symbols = Array.from(alphabet.slice(0x80,0x98)+alphabet.slice(0x99));
        const program = symbols.map(ch=>"print '"+ch+"';").join('\n');
        success('cp1251-127-symbols',execute('main{\n'+program+'\nreturn 0;};'),symbols.join('\n'));
        const prefix = 'main { return 0; };';
        assert.equal(translate(prefix.padEnd(1024*1024)).code,0);
        pass('exactly-1-MiB');
        success('line-breaks',execute('main {\rprint 1;\r\nprint 2;\nreturn 0;};'),'1\n2');
    }
    if (selected(2)) {
        group(2,'Коды таблицы лексем');
        // 7 лексем каркаса программы и 4089 лексем в 1363 инструкциях print.
        const limit = 'main {\n' + 'print 1;\n'.repeat(1363) + 'return 0;};';
        assert.equal(translate(limit,['-rpn']).code,0);
        const log = read(path.join(tmp,'test.log'));
        assert(log.includes('4096\t1365,12\t$\t$\tконец файла'));
        pass('lt-4096');
        reject('lt-4097',translate(limit.replace('return 0','return -0')),125);
    }
    if (stage === null) {
        group('+','Дополнительные проверки граничных случаев');
        for (const [label,code,body,msg] of [
            ['decimal',120,'print 12x;','десятичный'],
            ['range',123,'print 2147483649;','диапазона'],
            ['builtin',131,'declare string cmp;','повторное'],
            ['mixed',701,"print 1+'a';",'несовместимые'],
            ['branches',701,"print 1?2:'x';",'несовместимые'],
            ['extra-arg',703,'print pow(1,2,3);','аргументов'],
            ['empty-args',703,'print pow();','аргументов'],
            ['missing-colon',612,'print 1?2;','двоеточие'],
            ['unclosed',613,'print (1+2;','скобка']
        ]) reject(label,translate('main { '+body+' return 0; };'),code,msg);
        reject('function-repeat',translate('integer function a(){return 1;}; integer function a(){return 2;}; main{return 0;};'),131,'имя функции');
        reject('parameter-repeat',translate('integer function f(integer x, integer x){return x;}; main{return 0;};'),131);
        reject('forbidden-power-name',translate('main{declare integer pow;return 0;};'),131,'pow');
        reject('overflow-octal',translate('main{print 020000000001;return 0;};'),123);
        reject('missing-comma',translate('main{print pow(1 2);return 0;};'),608);
        reject('invalid-char-literal',translate("main{print '\t';return 0;};"),111);
        reject('empty-literal',translate("main{print '';return 0;};"),122);
        reject('numeric-id',translate('main{declare integer a1;return 0;};'),124);
        const readInt='main {declare integer x;read x; print x;return 0;};';
        reject('eof',execute(readInt),804,'закончились');
        reject('input-overflow',execute(readInt,'2147483648\n'),802);
        success('string-call',execute("string function f(string x){return 1?x:'Б';};main{print f('Я');return 0;};"),'Я');
        success('string-branch',execute("main{print 0?'а':'ё';print 1?'й':'ы';return 0;};"),'ё\nй');
        success('cmp-input',execute("main{declare string s;read s;print cmp(s,'Ё');return 0;};",'Ё\n'),'0');
        success('octal-condition',execute("main{print 010-8?'X':'Я';return 0;};"),'Я');
        success('nested-calls',execute("main{print pow(2,cmp('Б','А')+2);return 0;};"),'8');
        success('same-literal',execute("main{print cmp('Ж','Ж');print 'Ж';return 0;};"),'0\nЖ');
        const invalid=translate("main{print 'ы';print 1+'я';return 0;};");
        reject('russian-diagnostic',invalid,701,'несовместимые');
        for (const file of ['test.log','tree.txt'])
            assert(read(path.join(tmp,file)).includes('Ошибка 701: несовместимые типы (строка 1, позиция 23)'));
        success('unicode',execute('main {declare string s;read s; print s;return 0;};','Иван Петров\n'),'Иван Петров');
        for (const n of [200,900,1800,2044]){
            const sum=Array(n).fill('1').join('+');
            success('sum-'+n,execute('main { print '+sum+';return 0;};'),String(n));
        }
        const long=Array(1800).fill('1').join('+');
        success('lazy-long',execute('main{print 0?1/0:'+long+';return 0;};'),'1800');
        success('lazy-call',execute('integer function ask(){declare integer x;read x;return x;}; main{print 1?7:ask();print 0?pow(2,-1):9;return 0;};'),'7\n9');
        success('order',execute('integer function f(integer x){print x;return x;};main{print f(1)+f(2)*f(3);return 0;};'),'1\n2\n3\n7');
        success('forward',execute('main{print f(4);return 0;};integer function f(integer a){return a+1;};'),'5');
        const result=translate(read(path.join(root,'control.kaa')),['-rpn','-trace']);
        assert.equal(result.code,0);
        const log=read(path.join(tmp,'test.log'));
        for (const item of ['ТАБЛИЦА ЛЕКСЕМ','---- Таблица идентификаторов ------','ПОЛИЗ: 010 10 +',"ПОЛИЗ: 'A' 'A' cmp/2",'ПОЛИЗ: -020','Успешная трансляция']) assert(log.includes(item),item);
        assert(result.out.includes('Шаг ') && result.out.includes('ПОЛИЗ:'));
        const tree=read(path.join(tmp,'tree.txt'));
        for (const item of ['Шаг : Правило','Входная лента','Стек','SAVESTATE','RESSTATE','LENTA_END','ДЕРЕВО РАЗБОРА','S->tHS','G->?EKE'])
            assert(tree.includes(item),item);
        assert(!log.includes('SAVESTATE'));
        pass('full-log');
        // Записи cmp и pow должны связываться с ТИ и после преобразования в ПОЛИЗ.
        for (const fn of ['cmp','pow']) {
            const rows = log.split('\n').map(line=>line.split('|').map(x=>x.trim()));
            const row = rows.find(cells=>cells[1]===fn && cells[2]==='INTEGER' && cells[3]==='F');
            assert(row,fn);
            const index = row[0];
            assert(log.includes('\tвызов\t'+fn+'/2\t'+index+'\n'),fn);
        }
        pass('builtin-tables');

        // Обе таблицы контрольного примера должны сохранить номера строк ТЛ.
        const tables = log.split('ТАБЛИЦА ЛЕКСЕМ\n').slice(1).map(block =>
            block.split('\n').filter(line => /^\d+\t\d+,\d+\t/.test(line)).map(line => line.split('\t')));
        assert.equal(tables.length,2);
        const [before,after] = tables;
        assert.equal(before.length,after.length);
        for (const table of tables) {
            table.forEach((row,i) => {
                assert.equal(row.length,7);
                assert.equal(row[0],String(i));
                assert.equal(row[2].length,1);
                assert.equal(row[3].length,1);
            });
            assert.equal(table.at(-1)[2],'$');
        }
        const keys = {integer:'tt',string:'ts',function:'ff',declare:'dd',return:'rr',
            main:'mm',print:'pp',read:'ww',cmp:'ii',pow:'ii','010':'ll',"'A'":'lc'};
        for (const sign of '+-*/%') keys[sign]='v'+sign;
        for (const sign of ';,{}()=?:') keys[sign]=sign+sign;
        for (const [value,pair] of Object.entries(keys)) {
            const matches = before.filter(row=>row[5]===value);
            assert(matches.length,value);
            for (const row of matches) assert.equal(row[2]+row[3],pair,value);
        }
        pass('lt-codes');
        const fillers = after.filter(row => row[2]==='~');
        assert(fillers.length && fillers.every(row=>row[3]==='~' && row[5]==='~' && row[6]===''));
        assert(after.some(row=>row[2]==='?' && row[5]==='?:'));
        for (const fn of ['cmp','pow']) {
            const ids = before.filter(row=>row[5]===fn);
            const calls = after.filter(row=>row[5]===fn+'/2');
            assert.equal(calls.length,ids.length);
            calls.forEach((row,i)=>{
                assert.equal(row[2]+row[3],'@@');
                assert.equal(row[1],ids[i][1]);
                assert.equal(row[6],ids[i][6]);
            });
        }
        pass('lt-polish');
    }
    if (selected(6)) {
        group(6,'Подключение библиотеки и выполнение');
        const input = read(path.join(root,'control.kaa'));
        const folder = 'папка с пробелами';
        const out = path.join(folder,'program.js');
        const options = ['-in:demo.kaa','-out:'+out,'-log:demo.log'];
        fs.mkdirSync(path.join(tmp,folder));
        fs.writeFileSync(path.join(tmp,'demo.kaa'),sourceBytes(input));
        const compiled = run(exe,options);
        assert.equal(compiled.code,0,compiled.err);
        assert(!compiled.out.includes('Шаг '));
        assert(!read(path.join(tmp,'demo.log')).includes('Шаг '));
        assert(read(path.join(tmp,folder,'tree.txt')).includes('Шаг '));
        assert(read(path.join(tmp,folder,'out.txt')).startsWith('integer function zero()'));
        assert.equal(read(path.join(tmp,'demo.kaa')),input);
        assert.deepEqual(fs.readFileSync(path.join(tmp,folder,lib)),library);
        const js=read(path.join(tmp,out));
        assert(js.includes('const { default: kaa } = await import("./KAA2026Lib.cjs");'));
        for(const call of ['cmp','pow','read','print','add','sub','mul','div','rem','run'])
            assert(js.includes('kaa.'+call+'('),call);
        assert(!/function f_(cmp|pow)\b/.test(js));
        success('external-library',run(process.execPath,[out],'5\nAlice\nA\n'),read(path.join(root,'Results/control-run.txt')));
        assert.equal(run(exe,options).code,0);
        assert.equal(read(path.join(tmp,out)),js);
        pass('repeat-compile');
        const saved=path.join(root,'Results');
        assert.equal(read(path.join(saved,'program.js')),js,'Обновите контрольный program.js');
        assert.equal(read(path.join(saved,lib)),read(libraryPath));
        pass('saved-example');
        const isolated=path.join(tmp,'isolated');
        fs.mkdirSync(isolated);
        const copy=path.join(isolated,'KAA-2026.exe');
        fs.copyFileSync(exe,copy);
        const standAlone=['-in:demo.kaa','-out:isolated/local.js'];
        reject('missing-library',run(copy,standAlone),115,lib);
        assert(!fs.existsSync(path.join(isolated,'local.js')));
        fs.copyFileSync(libraryPath,path.join(isolated,lib));
        assert.equal(run(copy,standAlone).code,0);
        success('library-next-to-exe',run(process.execPath,['isolated/local.js'],'5\nAlice\nA\n'),read(path.join(root,'Results/control-run.txt')));
        reject('log-library',run(exe,['-in:demo.kaa','-log:'+lib]),104);
        reject('out-library',run(exe,['-in:demo.kaa','-out:'+lib]),104);
        reject('in-library',run(exe,['-in:'+lib,'-out:x.js']),104);
        assert.deepEqual(fs.readFileSync(path.join(tmp,lib)),library);
        fs.writeFileSync(path.join(tmp,folder,lib),'keep');
        reject('different-library',run(exe,options),115);
        assert.equal(read(path.join(tmp,folder,lib)),'keep');
        assert.equal(read(path.join(tmp,out)),js);
        success('js-names',execute("main{declare integer await;await=3;print await;return 0;};"),'3');
        success('cmp-lines',execute("main{declare string s;read s;print cmp(s,'Я');print cmp(s,s);print cmp('Я',s);return 0;};",'Яна\n'),'1\n0\n-1');
        success('large-exponent',execute('main{print pow(-1,2147483647);return 0;};'),'-1');
        success('input-order',execute('integer function get(){declare integer x;read x;return x;}; main{print get()-get();return 0;};','7\n2\n'),'5');
        success('empty-line',execute('main{declare string s;read s;print s;return 0;};','\n'),'\n');
        success('lazy-pow',execute('main{print 1?42:pow(2,31);return 0;};'),'42');
    }
    if (stage !== null) {
        console.log('PASS stage',stage,'total',count);
        fs.rmSync(tmp,{recursive:true,force:true});
        return;
    }
    const source = read(path.join(root,'Compiler','Error.cpp'));
    const catalog = Array.from(source.matchAll(/ERROR_ENTRY\((\d+), "([^"]+)"\)/g),m=>Number(m[1]));
    assert.equal(new Set(catalog).size,39,'Каталог ошибок');
    assert.equal(catalog.length,39,'Повтор кода диагностики');
    // Коды 0, 1, 126 и 700 защищают служебные структуры компилятора.
    const expected = catalog.filter(code=>![0,1,126,700].includes(code));
    assert.deepEqual(codes,new Set([...expected,801,802,803,804]),'Покрытие диагностик');
    console.log('PASS total',count,'compiler',expected.length,'runtime',4);
    fs.rmSync(tmp,{recursive:true,force:true});
} catch (error) {
    console.error('Файлы сбойного прогона сохранены в '+tmp);
    throw error;
}
