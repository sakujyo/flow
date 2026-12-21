'use strict';

const { assemble } = require('./assembler');

class FlowError extends Error {
  constructor(message, token) {
    super(token ? token.line + ':' + token.column + ': ' + message : message);
    this.name = 'FlowError';
  }
}

function lex(source) {
  const tokens = [];
  let i = 0, line = 1, column = 1;
  const push = (kind, value, l, c) => tokens.push({ kind, value, line: l, column: c });
  while (i < source.length) {
    const c = source[i];
    if (/\s/.test(c)) {
      if (c === '\n') { line++; column = 1; } else column++;
      i++; continue;
    }
    if (source.startsWith('//', i)) {
      while (i < source.length && source[i] !== '\n') { i++; column++; }
      continue;
    }
    if (source.startsWith('/*', i)) {
      const start = { line, column };
      i += 2; column += 2;
      while (i < source.length && !source.startsWith('*/', i)) {
        if (source[i] === '\n') { line++; column = 1; i++; }
        else { i++; column++; }
      }
      if (i === source.length) throw new FlowError('unterminated block comment', start);
      i += 2; column += 2; continue;
    }
    const rest = source.slice(i), startLine = line, startColumn = column;
    const number = /^(?:0[xX][0-9a-fA-F](?:_?[0-9a-fA-F])*|0[bB][01](?:_?[01])*|\d(?:_?\d)*)/.exec(rest);
    const ident = /^[A-Za-z_][A-Za-z0-9_]*/.exec(rest);
    const op = /^(->|==|!=|<=|>=|[{}():;,=+\-*\/%!<>])/.exec(rest);
    if (number || ident || op) {
      const value = (number || ident || op)[0];
      push(number ? 'number' : ident ? 'ident' : 'symbol', value, startLine, startColumn);
      i += value.length; column += value.length; continue;
    }
    throw new FlowError('unexpected character ' + JSON.stringify(c), { line, column });
  }
  tokens.push({ kind: 'eof', value: '', line, column });
  return tokens;
}

const PRECEDENCE = Object.freeze({
  '==': 1, '!=': 1, '<': 1, '<=': 1, '>': 1, '>=': 1,
  '+': 2, '-': 2, '*': 3, '/': 3,
});

class Parser {
  constructor(source) { this.tokens = lex(source); this.pos = 0; }
  get t() { return this.tokens[this.pos]; }
  take(value) {
    if (this.t.value !== value)
      throw new FlowError("expected '" + value + "', got '" + this.t.value + "'", this.t);
    return this.tokens[this.pos++];
  }
  ident() {
    if (this.t.kind !== 'ident') throw new FlowError('expected identifier', this.t);
    if (['fn', 'let', 'if', 'else', 'while', 'return', 'true', 'false'].includes(this.t.value))
      throw new FlowError("reserved word '" + this.t.value + "' cannot be an identifier", this.t);
    return this.tokens[this.pos++];
  }
  type() {
    const t = this.ident();
    if (!['u64', 'i64', 'bool'].includes(t.value))
      throw new FlowError("unknown type '" + t.value + "'", t);
    return t.value;
  }
  parse() {
    this.take('fn');
    const name = this.ident();
    if (name.value !== 'main') throw new FlowError("initial compiler requires 'fn main'", name);
    this.take('('); this.take(')'); this.take('->');
    const result = this.type(), body = this.block();
    if (this.t.kind !== 'eof') throw new FlowError('unexpected token after main function', this.t);
    return { result, body };
  }
  block() {
    this.take('{');
    const body = [];
    while (this.t.value !== '}') {
      if (this.t.kind === 'eof') throw new FlowError("expected '}'", this.t);
      body.push(this.statement());
    }
    this.take('}');
    return body;
  }
  statement() {
    if (this.t.value === 'let') {
      this.take('let');
      const name = this.ident();
      this.take(':'); const type = this.type();
      this.take('='); const value = this.expression(); this.take(';');
      return { kind: 'let', name: name.value, type, value, token: name };
    }
    if (this.t.value === 'if') {
      const token = this.take('if');
      const test = this.expression(), yes = this.block();
      const no = this.t.value === 'else' ? (this.take('else'), this.block()) : [];
      return { kind: 'if', test, yes, no, token };
    }
    if (this.t.value === 'while') {
      const token = this.take('while');
      const test = this.expression();
      return { kind: 'while', test, body: this.block(), token };
    }
    if (this.t.value === 'return') {
      const token = this.take('return');
      const value = this.expression(); this.take(';');
      return { kind: 'return', value, token };
    }
    if (this.t.kind === 'ident' && this.tokens[this.pos + 1].value === '=') {
      const name = this.ident(); this.take('=');
      const value = this.expression(); this.take(';');
      return { kind: 'set', name: name.value, value, token: name };
    }
    throw new FlowError('expected let, assignment, if, while, or return', this.t);
  }
  expression(min = 0) {
    let left;
    const t = this.t;
    if (t.value === '(') {
      this.take('('); left = this.expression(); this.take(')');
    } else if (t.value === '-' || t.value === '!') {
      this.pos++; left = { kind: 'unary', op: t.value, value: this.expression(4), token: t };
    } else if (t.value === 'true' || t.value === 'false') {
      this.pos++; left = { kind: 'bool', value: t.value === 'true', token: t };
    } else if (t.kind === 'number') {
      this.pos++;
      left = { kind: 'number', value: BigInt(t.value.replaceAll('_', '')), token: t };
    } else if (t.kind === 'ident') {
      this.pos++; left = { kind: 'name', name: t.value, token: t };
    } else throw new FlowError('expected expression', t);

    while (PRECEDENCE[this.t.value] !== undefined && PRECEDENCE[this.t.value] >= min) {
      const op = this.t, precedence = PRECEDENCE[op.value];
      this.pos++;
      left = { kind: 'binary', op: op.value, left, right: this.expression(precedence + 1), token: op };
    }
    return left;
  }
}

const I64_MIN = -(1n << 63n), I64_MAX = (1n << 63n) - 1n;
const U64_MAX = (1n << 64n) - 1n;

/* Conservative structural control-flow analysis. */
function analyzeBlock(body) {
  let fallsThrough = true;
  for (const s of body) {
    if (!fallsThrough)
      throw new FlowError('unreachable statement', s.token);

    if (s.kind === 'return') {
      s.fallsThrough = false;
    } else if (s.kind === 'if') {
      s.yesFallsThrough = analyzeBlock(s.yes);
      s.noFallsThrough = analyzeBlock(s.no);
      s.fallsThrough = s.yesFallsThrough || s.noFallsThrough;
    } else if (s.kind === 'while') {
      s.bodyFallsThrough = analyzeBlock(s.body);
      /* A loop is conservatively considered capable of terminating. */
      s.fallsThrough = true;
    } else {
      s.fallsThrough = true;
    }
    fallsThrough = s.fallsThrough;
  }
  return fallsThrough;
}

class Generator {
  constructor(resultType) {
    this.resultType = resultType;
    this.lines = [];
    this.scopes = [new Map()];
    this.nextLocal = 1;
    this.freeTemps = Array.from({ length: 16 }, (_, i) => 31 - i);
    this.labelId = 0;
  }
  emit(s) { this.lines.push(s); }
  label(prefix) { return prefix + '_' + this.labelId++; }
  scope() { this.scopes.push(new Map()); }
  unscope() { this.scopes.pop(); }
  lookup(name, token) {
    for (let i = this.scopes.length - 1; i >= 0; i--)
      if (this.scopes[i].has(name)) return this.scopes[i].get(name);
    throw new FlowError("unknown variable '" + name + "'", token);
  }
  local(name, type, token) {
    const scope = this.scopes[this.scopes.length - 1];
    if (scope.has(name)) throw new FlowError("duplicate variable '" + name + "'", token);
    if (this.nextLocal > 15) throw new FlowError('too many local variables (maximum 15)', token);
    const value = { reg: this.nextLocal++, type };
    scope.set(name, value);
    return value;
  }
  temp() {
    if (!this.freeTemps.length) throw new FlowError('expression requires more than 16 temporary registers');
    return this.freeTemps.pop();
  }
  release(reg) { if (reg >= 16) this.freeTemps.push(reg); }
  checkExpr(node, expected) {
    let type;
    if (node.kind === 'number') {
      type = expected === 'i64' ? 'i64' : 'u64';
      const min = type === 'i64' ? I64_MIN : 0n;
      const max = type === 'i64' ? I64_MAX : U64_MAX;
      if (node.value < min || node.value > max)
        throw new FlowError('integer literal is outside ' + type, node.token);
    } else if (node.kind === 'bool') type = 'bool';
    else if (node.kind === 'name') type = this.lookup(node.name, node.token).type;
    else if (node.kind === 'unary') {
      if (node.op === '-' && node.value.kind === 'number' &&
          expected === 'i64' && node.value.value === -I64_MIN) {
        node.value.type = 'i64';
        type = 'i64';
      } else {
        type = this.checkExpr(node.value, expected);
      }
      if (node.op === '!' && type !== 'bool') throw new FlowError("'!' requires bool", node.token);
      if (node.op === '-' && type === 'bool') throw new FlowError("unary '-' requires an integer", node.token);
    } else {
      const comparison = ['==', '!=', '<', '<=', '>', '>='].includes(node.op);
      const hint = n => {
        if (n.kind === 'name') return this.lookup(n.name, n.token).type;
        if (n.kind === 'bool') return 'bool';
        if (n.kind === 'unary') return hint(n.value);
        if (n.kind === 'binary') {
          if (['==', '!=', '<', '<=', '>', '>='].includes(n.op)) return 'bool';
          return hint(n.left) || hint(n.right);
        }
        return undefined;
      };
      const operandType = comparison
        ? (hint(node.left) || hint(node.right) || (expected === 'bool' ? undefined : expected))
        : expected;
      const a = this.checkExpr(node.left, operandType);
      const b = this.checkExpr(node.right, a);
      if (a !== b) throw new FlowError('type mismatch: ' + a + ' and ' + b, node.token);
      type = comparison ? 'bool' : a;
      if (a === 'bool' && !['==', '!='].includes(node.op))
        throw new FlowError("operator '" + node.op + "' requires integers", node.token);
    }
    if (expected && type !== expected)
      throw new FlowError('expected ' + expected + ', got ' + type, node.token);
    node.type = type;
    return type;
  }
  expression(node) {
    if (node.kind === 'number' || node.kind === 'bool') {
      const r = this.temp();
      const value = node.kind === 'bool' ? (node.value ? 1n : 0n) : node.value;
      if (value >= 0n && value <= 0xffffffffn) this.emit('LDI r' + r + ', ' + value);
      else this.emit('LDI64 r' + r + ', ' + value);
      return r;
    }
    if (node.kind === 'name') return this.lookup(node.name, node.token).reg;
    if (node.kind === 'unary') {
      const a = this.expression(node.value), out = this.temp();
      if (node.op === '-') {
        const zero = this.temp();
        this.emit('LDI r' + zero + ', 0');
        this.emit('SUB r' + out + ', r' + zero + ', r' + a);
        this.release(zero);
      } else {
        const one = this.temp();
        this.emit('LDI r' + one + ', 1');
        this.emit('XOR r' + out + ', r' + a + ', r' + one);
        this.release(one);
      }
      this.release(a);
      return out;
    }
    if (['==', '!=', '<', '<=', '>', '>='].includes(node.op)) {
      const out = this.temp(), yes = this.label('cmp_true');
      const no = this.label('cmp_false'), done = this.label('cmp_done');
      this.condition(node, yes, no);
      this.emit(no + ':'); this.emit('LDI r' + out + ', 0');
      this.emit('JMP ' + done);
      this.emit(yes + ':'); this.emit('LDI r' + out + ', 1');
      this.emit(done + ':');
      return out;
    }
    const a = this.expression(node.left), b = this.expression(node.right), out = this.temp();
    const op = {
      '+': 'ADD', '-': 'SUB', '*': 'MUL',
      '/': node.type === 'i64' ? 'DIVS' : 'DIVU',
    }[node.op];
    this.emit(op + ' r' + out + ', r' + a + ', r' + b);
    this.release(b); this.release(a);
    return out;
  }
  condition(node, yes, no) {
    if (node.kind === 'binary' && ['==', '!=', '<', '<=', '>', '>='].includes(node.op)) {
      const a = this.expression(node.left), b = this.expression(node.right);
      const signed = node.left.type === 'i64';
      const op = {
        '==': 'BEQ', '!=': 'BNE',
        '<': signed ? 'BLT' : 'BLTU',
        '>': signed ? 'BGT' : 'BGTU',
        '<=': signed ? 'BLE' : 'BLEU',
        '>=': signed ? 'BGE' : 'BGEU',
      }[node.op];
      this.emit(op + ' r' + a + ', r' + b + ', ' + yes);
      this.emit('JMP ' + no);
      this.release(b); this.release(a);
    } else {
      const value = this.expression(node), zero = this.temp();
      this.emit('LDI r' + zero + ', 0');
      this.emit('BNE r' + value + ', r' + zero + ', ' + yes);
      this.emit('JMP ' + no);
      this.release(zero); this.release(value);
    }
  }
  statements(body) {
    this.scope();
    for (const s of body) this.statement(s);
    this.unscope();
  }
  statement(s) {
    if (s.kind === 'let') {
      const type = this.checkExpr(s.value, s.type);
      const value = this.expression(s.value);
      const target = this.local(s.name, type, s.token);
      this.emit('MOV r' + target.reg + ', r' + value);
      this.release(value);
    } else if (s.kind === 'set') {
      const target = this.lookup(s.name, s.token);
      this.checkExpr(s.value, target.type);
      const value = this.expression(s.value);
      this.emit('MOV r' + target.reg + ', r' + value);
      this.release(value);
    } else if (s.kind === 'if') {
      this.checkExpr(s.test, 'bool');
      const yes = this.label('if_yes'), no = this.label('if_no'), end = this.label('if_end');
      this.condition(s.test, yes, no);
      this.emit(yes + ':'); this.statements(s.yes);
      if (s.yesFallsThrough) this.emit('JMP ' + end);
      this.emit(no + ':'); this.statements(s.no);
      if (s.fallsThrough) this.emit(end + ':');
    } else if (s.kind === 'while') {
      this.checkExpr(s.test, 'bool');
      const start = this.label('while_start'), body = this.label('while_body'), end = this.label('while_end');
      this.emit(start + ':'); this.condition(s.test, body, end);
      this.emit(body + ':'); this.statements(s.body);
      if (s.bodyFallsThrough) this.emit('JMP ' + start);
      this.emit(end + ':');
    } else if (s.kind === 'return') {
      this.checkExpr(s.value, this.resultType);
      const value = this.expression(s.value);
      this.emit('MOV r0, r' + value);
      this.emit('HALT');
      this.release(value);
    }
  }
  compile(body) {
    this.statements(body);
    return this.lines.join('\n') + '\n';
  }
}

function compile(source) {
  const parsed = new Parser(source).parse();
  if (analyzeBlock(parsed.body))
    throw new FlowError('main function can reach its end without returning a value');
  const assembly = new Generator(parsed.result).compile(parsed.body);
  return { assembly, binary: assemble(assembly) };
}

module.exports = { compile, FlowError };
