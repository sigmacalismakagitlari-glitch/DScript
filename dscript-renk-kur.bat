@echo off
chcp 65001 >nul
if /i "%~1"=="--no-elevate" goto :RUN_PS
net session >nul 2>&1
if %errorlevel% neq 0 (
    echo Yonetici izni isteniyor ^(C:\Program Files\DScript kurulumu icin^)...
    powershell -NoProfile -Command "try { Start-Process -FilePath '%~f0' -ArgumentList '--no-elevate' -Verb RunAs } catch { exit 1 }"
    if %errorlevel% equ 0 exit /b
)

:RUN_PS
set "BAT_PATH=%~f0"
powershell -NoProfile -ExecutionPolicy Bypass -Command "$c = [System.IO.File]::ReadAllText($env:BAT_PATH, [System.Text.Encoding]::UTF8); $m = '#__PS_' + 'START__'; $i = $c.IndexOf($m); Invoke-Expression $c.Substring($i + $m.Length)"
echo.
pause
exit /b

#__PS_START__
Add-Type -AssemblyName System.IO.Compression
Add-Type -AssemblyName System.IO.Compression.FileSystem
Add-Type -AssemblyName System.Drawing

$utf8NoBom = [System.Text.UTF8Encoding]::new($false)
$batDir = Split-Path -Parent $env:BAT_PATH
$extRoot = Join-Path $env:USERPROFILE ".vscode\extensions"
New-Item -ItemType Directory -Force -Path $extRoot | Out-Null

# ==========================================
# 1. ds.exe KOPYALAMA (C:\Program Files\DScript)
# ==========================================
$isAdmin = ([Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)
$installDir = if ($isAdmin) { "C:\Program Files\DScript" } else { Join-Path $env:LOCALAPPDATA "DScript" }
$pathScope = if ($isAdmin) { "Machine" } else { "User" }

New-Item -ItemType Directory -Force -Path $installDir | Out-Null

$srcExe = Join-Path $batDir "ds.exe"
$dstExe = Join-Path $installDir "ds.exe"
if (Test-Path $srcExe) {
    Copy-Item -Path $srcExe -Destination $dstExe -Force
    Write-Host "[OK] ds.exe kopyalandi: $dstExe" -ForegroundColor Green
} else {
    Write-Host "[UYARI] Bu klasorde ds.exe bulunamadi! Once g++ ile ds.exe derleyin." -ForegroundColor Yellow
}

$srcIco = Join-Path $batDir "DScript.ico"
if (Test-Path $srcIco) {
    Copy-Item -Path $srcIco -Destination (Join-Path $installDir "DScript.ico") -Force
}

$currentPath = [Environment]::GetEnvironmentVariable("Path", $pathScope)
$pathParts = @()
if ($currentPath) { $pathParts = $currentPath -split ";" | Where-Object { $_ -ne "" } }
if ($pathParts -notcontains $installDir) {
    $newPath = ($pathParts + $installDir) -join ";"
    [Environment]::SetEnvironmentVariable("Path", $newPath, $pathScope)
    Write-Host "[OK] PATH guncellendi ($pathScope): $installDir" -ForegroundColor Green
} else {
    Write-Host "[BILGI] PATH zaten kayitli: $installDir" -ForegroundColor Cyan
}

# ==========================================
# 2. PNG IKON OLUSTURMA (Hatasiz VS Code ikonu)
# ==========================================
$bmp = New-Object System.Drawing.Bitmap 128, 128
$g = [System.Drawing.Graphics]::FromImage($bmp)
$g.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::AntiAlias
$g.Clear([System.Drawing.Color]::Transparent)

if (Test-Path $srcIco) {
    try {
        $ico = New-Object System.Drawing.Icon($srcIco, 128, 128)
        $g.DrawIcon($ico, (New-Object System.Drawing.Rectangle(0, 0, 128, 128)))
        $ico.Dispose()
    } catch {
        $pts = @(
            [System.Drawing.PointF]::new(64, 8),
            [System.Drawing.PointF]::new(80, 44),
            [System.Drawing.PointF]::new(118, 48),
            [System.Drawing.PointF]::new(90, 74),
            [System.Drawing.PointF]::new(98, 114),
            [System.Drawing.PointF]::new(64, 94),
            [System.Drawing.PointF]::new(30, 114),
            [System.Drawing.PointF]::new(38, 74),
            [System.Drawing.PointF]::new(10, 48),
            [System.Drawing.PointF]::new(48, 44)
        )
        $brush = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(255, 250, 204, 21))
        $g.FillPolygon($brush, $pts)
        $brush.Dispose()
    }
} else {
    $pts = @(
        [System.Drawing.PointF]::new(64, 8),
        [System.Drawing.PointF]::new(80, 44),
        [System.Drawing.PointF]::new(118, 48),
        [System.Drawing.PointF]::new(90, 74),
        [System.Drawing.PointF]::new(98, 114),
        [System.Drawing.PointF]::new(64, 94),
        [System.Drawing.PointF]::new(30, 114),
        [System.Drawing.PointF]::new(38, 74),
        [System.Drawing.PointF]::new(10, 48),
        [System.Drawing.PointF]::new(48, 44)
    )
    $brush = New-Object System.Drawing.SolidBrush([System.Drawing.Color]::FromArgb(255, 250, 204, 21))
    $g.FillPolygon($brush, $pts)
    $brush.Dispose()
}
$g.Dispose()
$ms = New-Object System.IO.MemoryStream
$bmp.Save($ms, [System.Drawing.Imaging.ImageFormat]::Png)
$iconBytes = $ms.ToArray()
$ms.Dispose()
$bmp.Dispose()

# ==========================================
# 3. VS CODE EKLENTI DOSYALARI
# ==========================================
$contentTypesXml = @'
<?xml version="1.0" encoding="utf-8"?>
<Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types">
  <Default Extension=".json" ContentType="application/json" />
  <Default Extension=".js" ContentType="application/javascript" />
  <Default Extension=".png" ContentType="image/png" />
  <Default Extension=".vsixmanifest" ContentType="text/xml" />
</Types>
'@

$vsixManifest = @'
<?xml version="1.0" encoding="utf-8"?>
<PackageManifest Version="2.0.0" xmlns="http://schemas.microsoft.com/developer/vsx-schema/2011" xmlns:d="http://schemas.microsoft.com/developer/vsx-schema-design/2011">
  <Metadata>
    <Identity Language="en-US" Id="dscript-lang" Version="0.8.0" Publisher="dscript" />
    <DisplayName>DScript (.ds)</DisplayName>
    <Description xml:space="preserve">DScript ozel renkler, Problems denetimi ve Run butonu</Description>
    <Categories>Programming Languages</Categories>
  </Metadata>
  <Installation>
    <InstallationTarget Id="Microsoft.VisualStudio.Code" Version="[1.66.0,)" />
  </Installation>
  <Dependencies />
  <Assets>
    <Asset Type="Microsoft.VisualStudio.Code.Manifest" Path="extension/package.json" Addressable="true" />
  </Assets>
</PackageManifest>
'@

$packageJson = @'
{
  "name": "dscript-lang",
  "displayName": "DScript (.ds)",
  "description": "DScript ozel renkler, canli hata denetimi ve calistirma butonu",
  "version": "0.8.0",
  "publisher": "dscript",
  "icon": "icons/ds-icon.png",
  "engines": {
    "vscode": "^1.66.0"
  },
  "categories": [
    "Programming Languages"
  ],
  "activationEvents": [
    "onLanguage:dscript"
  ],
  "main": "./extension.js",
  "contributes": {
    "commands": [
      {
        "command": "dscript.runFile",
        "title": "Run DScript File",
        "icon": "$(play)"
      }
    ],
    "menus": {
      "editor/title/run": [
        {
          "command": "dscript.runFile",
          "when": "resourceLangId == dscript",
          "group": "navigation"
        }
      ]
    },
    "languages": [
      {
        "id": "dscript",
        "aliases": ["DScript", "ds"],
        "extensions": [".ds"],
        "icon": {
          "light": "./icons/ds-icon.png",
          "dark": "./icons/ds-icon.png"
        },
        "configuration": "./language-configuration.json"
      }
    ],
    "grammars": [
      {
        "language": "dscript",
        "scopeName": "source.dscript",
        "path": "./syntaxes/dscript.tmLanguage.json"
      }
    ]
  }
}
'@

$langConfig = @'
{
  "comments": {
    "lineComment": "#"
  },
  "brackets": [
    ["{", "}"],
    ["[", "]"],
    ["(", ")"]
  ],
  "autoClosingPairs": [
    { "open": "{", "close": "}" },
    { "open": "[", "close": "]" },
    { "open": "(", "close": ")" },
    { "open": "\"", "close": "\"", "notIn": ["string"] }
  ],
  "surroundingPairs": [
    ["{", "}"],
    ["[", "]"],
    ["(", ")"],
    ["\"", "\""]
  ]
}
'@

$tmLanguage = @'
{
  "$schema": "https://raw.githubusercontent.com/martinring/tmlanguage/master/tmlanguage.json",
  "name": "DScript",
  "scopeName": "source.dscript",
  "patterns": [
    {
      "name": "comment.line.number-sign.ds",
      "match": "#.*$"
    },
    {
      "name": "string.quoted.double.ds",
      "begin": "\"",
      "beginCaptures": {
        "0": { "name": "punctuation.definition.string.begin.ds" }
      },
      "end": "\"",
      "endCaptures": {
        "0": { "name": "punctuation.definition.string.end.ds" }
      },
      "patterns": [
        {
          "name": "constant.character.escape.ds",
          "match": "\\\\."
        }
      ]
    },
    {
      "name": "keyword.control.ds",
      "match": "(?<![\\p{L}\\p{N}_])(if|else|repeat|while|and|or)(?![\\p{L}\\p{N}_])"
    },
    {
      "name": "constant.language.boolean.true.ds",
      "match": "(?<![\\p{L}\\p{N}_])true(?![\\p{L}\\p{N}_])"
    },
    {
      "name": "constant.language.boolean.false.ds",
      "match": "(?<![\\p{L}\\p{N}_])false(?![\\p{L}\\p{N}_])"
    },
    {
      "name": "support.function.color.ds",
      "match": "(?<![\\p{L}\\p{N}_])color(?![\\p{L}\\p{N}_])"
    },
    {
      "name": "support.function.ds",
      "match": "(?<![\\p{L}\\p{N}_])(write|sleep|add|del|rand\\d*)(?![\\p{L}\\p{N}_])"
    },
    {
      "name": "support.function.ds",
      "match": "(?<![\\p{L}\\p{N}_])a(?=\\s*\\()"
    },
    {
      "name": "constant.numeric.ds",
      "match": "(?<![\\p{L}\\p{N}_])\\d+(\\.\\d+)?(?![\\p{L}\\p{N}_])"
    },
    {
      "name": "keyword.operator.ds",
      "match": "==|!=|<=|>=|&&|\\|\\||[=<>+\\-*/!]"
    }
  ]
}
'@

$extensionJs = @'
'use strict';
const vscode = require('vscode');
const fs = require('fs');
const path = require('path');

const VALID_COLORS = new Set([
  'red', 'green', 'blue', 'yellow', 'purple', 'magenta', 'cyan', 'white', 'gray', 'grey', 'reset', 'default', 'normal',
  'kirmizi', 'yesil', 'mavi', 'sari', 'mor', 'turkuaz', 'beyaz', 'gri', 'varsayilan'
]);

function parseRandCount(name) {
  if (name === 'rand') return 0;
  if (name.length > 4 && name.startsWith('rand')) {
    const tail = name.slice(4);
    if (!/^\d+$/.test(tail)) return -1;
    const count = Number(tail);
    if (!Number.isSafeInteger(count) || count < 1 || count > 65535) return -2;
    return count;
  }
  return -1;
}

function isReservedRandName(name) {
  return parseRandCount(name) !== -1;
}

function isIdentStart(ch) {
  return /[A-Za-z_]/.test(ch) || ch.charCodeAt(0) >= 0x80;
}

function isIdentChar(ch) {
  return /[A-Za-z0-9_]/.test(ch) || ch.charCodeAt(0) >= 0x80;
}

function tokenize(src, diagnostics, commentRanges) {
  const tokens = [];
  let i = 0;
  let line = 0;
  let col = 0;

  while (i < src.length) {
    const ch = src[i];

    if (ch === '\r') {
      i++;
    } else if (ch === ' ' || ch === '\t') {
      i++;
      col++;
    } else if (ch === '#') {
      const startCol = col;
      while (i < src.length && src[i] !== '\n') {
        if (src[i] !== '\r') col++;
        i++;
      }
      if (commentRanges) {
        commentRanges.push(new vscode.Range(line, startCol, line, col));
      }
    } else if (ch === '\n') {
      tokens.push({ type: 'NEWLINE', text: '\\n', line, col, endCol: col + 1 });
      line++;
      col = 0;
      i++;
    } else if (/[0-9]/.test(ch)) {
      const start = i;
      const startCol = col;
      let dot = false;
      while (i < src.length && (/[0-9]/.test(src[i]) || src[i] === '.')) {
        if (src[i] === '.') {
          if (dot) break;
          dot = true;
        }
        i++;
        col++;
      }
      const numStr = src.slice(start, i);
      tokens.push({
        type: 'NUMBER',
        text: numStr,
        num: Number(numStr),
        line,
        col: startCol,
        endCol: col
      });
    } else if (ch === '"') {
      const startLine = line;
      const startCol = col;
      i++;
      col++;
      let strVal = '';
      let closed = false;
      while (i < src.length) {
        const c = src[i];
        if (c === '"') {
          i++;
          col++;
          closed = true;
          break;
        }
        if (c === '\\' && i + 1 < src.length) {
          const esc = src[i + 1];
          if (esc === 'n') strVal += '\n';
          else if (esc === 't') strVal += '\t';
          else strVal += esc;
          i += 2;
          col += 2;
          continue;
        }
        if (c === '\n') {
          break;
        }
        if (c !== '\r') {
          strVal += c;
          col++;
        }
        i++;
      }
      if (!closed) {
        diagnostics.push(new vscode.Diagnostic(
          new vscode.Range(startLine, startCol, startLine, startCol + 1),
          'Kapatilmamis metin (string)!',
          vscode.DiagnosticSeverity.Error
        ));
      }
      tokens.push({
        type: 'STRING',
        text: '""',
        strVal,
        line: startLine,
        col: startCol,
        endCol: Math.max(col, startCol + 1)
      });
    } else if (isIdentStart(ch)) {
      const start = i;
      const startCol = col;
      while (i < src.length && isIdentChar(src[i])) {
        i++;
        col++;
      }
      const word = src.slice(start, i);
      let type = 'IDENT';
      if (word === 'true') type = 'TRUE_KW';
      else if (word === 'false') type = 'FALSE_KW';
      else if (word === 'if') type = 'IF_KW';
      else if (word === 'else') type = 'ELSE_KW';
      else if (word === 'repeat') type = 'REPEAT_KW';
      else if (word === 'while') type = 'WHILE_KW';
      else if (word === 'and') type = 'AND_KW';
      else if (word === 'or') type = 'OR_KW';
      tokens.push({ type, text: word, line, col: startCol, endCol: col });
    } else if (ch === '=' && src[i + 1] === '=') {
      tokens.push({ type: 'EQEQ', text: '==', line, col, endCol: col + 2 });
      i += 2; col += 2;
    } else if (ch === '!' && src[i + 1] === '=') {
      tokens.push({ type: 'NEQ', text: '!=', line, col, endCol: col + 2 });
      i += 2; col += 2;
    } else if (ch === '<' && src[i + 1] === '=') {
      tokens.push({ type: 'LE', text: '<=', line, col, endCol: col + 2 });
      i += 2; col += 2;
    } else if (ch === '>' && src[i + 1] === '=') {
      tokens.push({ type: 'GE', text: '>=', line, col, endCol: col + 2 });
      i += 2; col += 2;
    } else if (ch === '&' && src[i + 1] === '&') {
      tokens.push({ type: 'ANDAND', text: '&&', line, col, endCol: col + 2 });
      i += 2; col += 2;
    } else if (ch === '|' && src[i + 1] === '|') {
      tokens.push({ type: 'OROR', text: '||', line, col, endCol: col + 2 });
      i += 2; col += 2;
    } else {
      const map = {
        '+': 'PLUS', '-': 'MINUS', '*': 'MUL', '/': 'DIV', '!': 'BANG',
        '=': 'EQ', '<': 'LT', '>': 'GT',
        '(': 'LPAREN', ')': 'RPAREN', '[': 'LBRACKET', ']': 'RBRACKET',
        '{': 'LBRACE', '}': 'RBRACE', ',': 'COMMA'
      };
      if (map[ch]) {
        tokens.push({ type: map[ch], text: ch, line, col, endCol: col + 1 });
      } else {
        diagnostics.push(new vscode.Diagnostic(
          new vscode.Range(line, col, line, col + 1),
          `Taninmayan karakter '${ch}'`,
          vscode.DiagnosticSeverity.Error
        ));
      }
      i++;
      col++;
    }
  }

  tokens.push({ type: 'EOF', text: 'EOF', line, col, endCol: col + 1 });
  return tokens;
}

class ParseError extends Error {
  constructor(message, tok) {
    super(message);
    this.tok = tok;
  }
}

class Analyzer {
  constructor(tokens, diagnostics) {
    this.tokens = tokens;
    this.diagnostics = diagnostics;
    this.pos = 0;
    this.definedVars = new Set();
  }

  curr() { return this.tokens[this.pos]; }
  peek() { return this.pos + 1 < this.tokens.length ? this.tokens[this.pos + 1] : this.tokens[this.tokens.length - 1]; }
  advance() { if (this.pos + 1 < this.tokens.length) this.pos++; }

  report(msg, tok) {
    const t = tok || this.curr();
    this.diagnostics.push(new vscode.Diagnostic(
      new vscode.Range(t.line, t.col, t.line, Math.max(t.endCol, t.col + 1)),
      msg,
      vscode.DiagnosticSeverity.Error
    ));
  }

  synchronize() {
    while (this.curr().type !== 'EOF' && this.curr().type !== 'NEWLINE' && this.curr().type !== 'RBRACE') {
      this.advance();
    }
    while (this.curr().type === 'NEWLINE') this.advance();
  }

  canContinueConcat(t) {
    return t === 'STRING' || t === 'NUMBER' || t === 'TRUE_KW' ||
           t === 'FALSE_KW' || t === 'IDENT' || t === 'LPAREN';
  }

  analyzeAll() {
    while (this.curr().type === 'NEWLINE') this.advance();
    while (this.curr().type !== 'EOF') {
      const startPos = this.pos;
      try {
        this.parseStatement();
        if (this.curr().type !== 'NEWLINE' && this.curr().type !== 'EOF') {
          throw new ParseError(`Beklenmeyen ifade '${this.curr().text}'`, this.curr());
        }
        while (this.curr().type === 'NEWLINE') this.advance();
      } catch (e) {
        this.report(e.message, e instanceof ParseError ? e.tok : this.curr());
        this.synchronize();
        if (this.pos === startPos && this.curr().type !== 'EOF') this.advance();
      }
    }
  }

  parseBlockStmts(stopOnElse) {
    while (this.curr().type === 'NEWLINE') this.advance();
    while (this.curr().type !== 'RBRACE' &&
           !(stopOnElse && this.curr().type === 'ELSE_KW') &&
           this.curr().type !== 'EOF') {
      const startPos = this.pos;
      try {
        this.parseStatement();
        if (this.curr().type !== 'NEWLINE' &&
            this.curr().type !== 'RBRACE' &&
            !(stopOnElse && this.curr().type === 'ELSE_KW') &&
            this.curr().type !== 'EOF') {
          throw new ParseError(`Beklenmeyen ifade '${this.curr().text}'`, this.curr());
        }
        while (this.curr().type === 'NEWLINE') this.advance();
      } catch (e) {
        this.report(e.message, e instanceof ParseError ? e.tok : this.curr());
        this.synchronize();
        if (this.pos === startPos && this.curr().type !== 'EOF' && this.curr().type !== 'RBRACE') {
          this.advance();
        }
      }
    }
  }

  parseStatement() {
    if (this.curr().type === 'IF_KW') return this.parseIf();
    if (this.curr().type === 'REPEAT_KW') return this.parseRepeat();
    if (this.curr().type === 'WHILE_KW') return this.parseWhile();
    if (this.curr().type === 'IDENT' && this.peek().type === 'EQ') {
      const nameTok = this.curr();
      if (isReservedRandName(nameTok.text)) {
        this.report(`'${nameTok.text}' degisken adi olarak kullanilamaz!`, nameTok);
      }
      this.advance();
      this.advance();
      this.parseExpr();
      this.definedVars.add(nameTok.text);
      return;
    }
    this.parseExpr();
  }

  parseRepeat() {
    const kwTok = this.curr();
    this.advance();
    if (this.curr().type !== 'LPAREN') {
      throw new ParseError("repeat(...) icin '(' bekleniyordu", this.curr());
    }
    this.advance();
    const countMeta = this.parseExpr();
    if (countMeta.kind === 'STR' || countMeta.kind === 'BOOL' || countMeta.kind === 'LIST') {
      this.report('repeat() sadece sayi kabul eder!', countMeta.tok);
    }
    if (this.curr().type !== 'RPAREN') {
      throw new ParseError("repeat(...) sonunda ')' bekleniyordu", this.curr());
    }
    this.advance();
    while (this.curr().type === 'NEWLINE') this.advance();
    if (this.curr().type !== 'LBRACE') {
      throw new ParseError("repeat blogu icin '{' bekleniyordu", this.curr());
    }
    this.advance();
    this.parseBlockStmts(false);
    if (this.curr().type !== 'RBRACE') {
      throw new ParseError("repeat blogu sonunda '}' bekleniyordu", kwTok);
    }
    this.advance();
  }

  parseWhile() {
    const kwTok = this.curr();
    this.advance();
    if (this.curr().type !== 'LPAREN') {
      throw new ParseError("while(...) icin '(' bekleniyordu", this.curr());
    }
    this.advance();
    this.parseExpr();
    if (this.curr().type !== 'RPAREN') {
      throw new ParseError("while(...) kosulunun sonunda ')' bekleniyordu", this.curr());
    }
    this.advance();
    while (this.curr().type === 'NEWLINE') this.advance();
    if (this.curr().type !== 'LBRACE') {
      throw new ParseError("while blogu icin '{' bekleniyordu", this.curr());
    }
    this.advance();
    this.parseBlockStmts(false);
    if (this.curr().type !== 'RBRACE') {
      throw new ParseError("while blogu sonunda '}' bekleniyordu", kwTok);
    }
    this.advance();
  }

  parseIf() {
    const kwTok = this.curr();
    this.advance();
    if (this.curr().type !== 'LPAREN') {
      throw new ParseError("if(...) icin '(' bekleniyordu", this.curr());
    }
    this.advance();
    this.parseExpr();
    if (this.curr().type !== 'RPAREN') {
      throw new ParseError("if(...) kosulunun sonunda ')' bekleniyordu", this.curr());
    }
    this.advance();
    while (this.curr().type === 'NEWLINE') this.advance();
    if (this.curr().type !== 'LBRACE') {
      throw new ParseError("if blogu icin '{' bekleniyordu", this.curr());
    }
    this.advance();

    this.parseBlockStmts(true);

    if (this.curr().type === 'ELSE_KW') {
      this.advance();
      this.parseBlockStmts(false);
      if (this.curr().type !== 'RBRACE') {
        throw new ParseError("if/else blogu sonunda '}' bekleniyordu", kwTok);
      }
      this.advance();
    } else {
      if (this.curr().type !== 'RBRACE') {
        throw new ParseError("if blogu sonunda '}' bekleniyordu", kwTok);
      }
      this.advance();

      const savedPos = this.pos;
      while (this.curr().type === 'NEWLINE') this.advance();
      if (this.curr().type === 'ELSE_KW') {
        this.advance();
        while (this.curr().type === 'NEWLINE') this.advance();
        if (this.curr().type === 'IF_KW') {
          this.parseIf();
        } else {
          if (this.curr().type !== 'LBRACE') {
            throw new ParseError("else blogu icin '{' bekleniyordu", this.curr());
          }
          this.advance();
          this.parseBlockStmts(false);
          if (this.curr().type !== 'RBRACE') {
            throw new ParseError("else blogu sonunda '}' bekleniyordu", this.curr());
          }
          this.advance();
        }
      } else {
        this.pos = savedPos;
      }
    }
  }

  parseListMutCall(fnName) {
    this.advance();
    let listTok = null;
    if (this.curr().type === 'LBRACKET') {
      this.advance();
      if (this.curr().type !== 'IDENT') {
        throw new ParseError(`${fnName}([...]) icinde liste degisken adi bekleniyordu`, this.curr());
      }
      listTok = this.curr();
      if (isReservedRandName(listTok.text)) {
        this.report(`'${listTok.text}' degisken adi olarak kullanilamaz!`, listTok);
      } else if (!this.definedVars.has(listTok.text)) {
        this.report(`Tanimsiz liste '${listTok.text}'`, listTok);
      }
      this.advance();
      if (this.curr().type !== 'RBRACKET') {
        throw new ParseError(`${fnName}([liste]...) sonunda ']' bekleniyordu`, this.curr());
      }
      this.advance();
      if (this.curr().type === 'COMMA') this.advance();
    } else if (this.curr().type === 'IDENT') {
      listTok = this.curr();
      if (isReservedRandName(listTok.text)) {
        this.report(`'${listTok.text}' degisken adi olarak kullanilamaz!`, listTok);
      } else if (!this.definedVars.has(listTok.text)) {
        this.report(`Tanimsiz liste '${listTok.text}'`, listTok);
      }
      this.advance();
      if (this.curr().type !== 'COMMA') {
        throw new ParseError(`${fnName}(liste, deger) kullaniminda ',' bekleniyordu`, this.curr());
      }
      this.advance();
    } else {
      throw new ParseError(`${fnName}([liste]deger) veya ${fnName}(liste, deger) seklinde kullanilmalidir`, this.curr());
    }

    const argMeta = this.parseExpr();
    if (fnName === 'del') {
      if (argMeta.kind === 'NUM') {
        if (!Number.isInteger(argMeta.num) || argMeta.num < 1) {
          this.report('del() indeksi 1 veya daha buyuk tam sayi olmalidir!', argMeta.tok);
        }
      } else if (argMeta.kind === 'STR' || argMeta.kind === 'BOOL' || argMeta.kind === 'LIST') {
        this.report('del() indeksi tam sayi olmalidir!', argMeta.tok);
      }
    }

    if (this.curr().type !== 'RPAREN') {
      throw new ParseError(`${fnName}(...) cagrisinda ')' eksik`, this.curr());
    }
    this.advance();
    return { kind: 'NULL', tok: listTok };
  }

  parseExpr() {
    let left = this.parseOr();
    while (this.canContinueConcat(this.curr().type)) {
      this.parseOr();
      left = { kind: 'STR', tok: left.tok };
    }
    return left;
  }

  parseOr() {
    let left = this.parseAnd();
    while (this.curr().type === 'OR_KW' || this.curr().type === 'OROR') {
      const opTok = this.curr();
      this.advance();
      this.parseAnd();
      left = { kind: 'BOOL', tok: opTok };
    }
    return left;
  }

  parseAnd() {
    let left = this.parseComparison();
    while (this.curr().type === 'AND_KW' || this.curr().type === 'ANDAND') {
      const opTok = this.curr();
      this.advance();
      this.parseComparison();
      left = { kind: 'BOOL', tok: opTok };
    }
    return left;
  }

  parseComparison() {
    let left = this.parseAddSub();
    while (['EQEQ', 'EQ', 'NEQ', 'LT', 'GT', 'LE', 'GE'].includes(this.curr().type)) {
      const opTok = this.curr();
      this.advance();
      this.parseAddSub();
      left = { kind: 'BOOL', tok: opTok };
    }
    return left;
  }

  parseAddSub() {
    let left = this.parseTerm();
    while (this.curr().type === 'PLUS' || this.curr().type === 'MINUS') {
      const op = this.curr();
      this.advance();
      const right = this.parseTerm();
      if (op.type === 'MINUS' && (left.kind === 'STR' || right.kind === 'STR' || left.kind === 'BOOL' || right.kind === 'BOOL')) {
        this.report('Cikarma sadece sayilarla yapilir', op);
      }
      left = { kind: (left.kind === 'STR' || right.kind === 'STR') ? 'STR' : 'ANY', tok: left.tok };
    }
    return left;
  }

  parseTerm() {
    let left = this.parseFactor();
    while (this.curr().type === 'MUL' || this.curr().type === 'DIV') {
      const op = this.curr();
      this.advance();
      const right = this.parseFactor();
      if (op.type === 'DIV' && right.kind === 'NUM' && right.num === 0) {
        this.report('Sifira bolme hatasi!', right.tok);
      }
      left = { kind: 'NUM', tok: left.tok };
    }
    return left;
  }

  parseFactor() {
    let node = this.parsePrimary();
    while (this.curr().type === 'LBRACKET') {
      const brTok = this.curr();
      this.advance();
      const idx = this.parseExpr();
      if (idx.kind === 'NUM') {
        if (!Number.isInteger(idx.num) || idx.num < 1) {
          this.report('Liste indeksi 1 veya daha buyuk tam sayi olmalidir!', idx.tok);
        }
      } else if (idx.kind === 'STR' || idx.kind === 'BOOL' || idx.kind === 'LIST') {
        this.report('Liste indeksi tam sayi olmalidir!', idx.tok);
      }
      if (this.curr().type !== 'RBRACKET') {
        throw new ParseError("Indeks sonunda ']' bekleniyordu", this.curr());
      }
      this.advance();
      node = { kind: 'ANY', tok: brTok };
    }
    return node;
  }

  parsePrimary() {
    const tok = this.curr();

    if (tok.type === 'PLUS' || tok.type === 'MINUS' || tok.type === 'BANG') {
      this.advance();
      const val = this.parseFactor();
      return { kind: tok.type === 'BANG' ? 'BOOL' : val.kind, tok };
    }
    if (tok.type === 'NUMBER') {
      this.advance();
      return { kind: 'NUM', num: tok.num, tok };
    }
    if (tok.type === 'TRUE_KW' || tok.type === 'FALSE_KW') {
      this.advance();
      return { kind: 'BOOL', tok };
    }
    if (tok.type === 'STRING') {
      this.advance();
      return { kind: 'STR', strVal: tok.strVal, tok };
    }
    if (tok.type === 'LPAREN') {
      this.advance();
      const inner = this.parseExpr();
      if (this.curr().type !== 'RPAREN') {
        throw new ParseError("')' bekleniyordu", this.curr());
      }
      this.advance();
      return inner;
    }
    if (tok.type === 'LBRACKET') {
      this.advance();
      while (this.curr().type === 'NEWLINE') this.advance();
      if (this.curr().type !== 'RBRACKET') {
        while (true) {
          while (this.curr().type === 'NEWLINE') this.advance();
          if (this.curr().type === 'IDENT' && this.peek().type !== 'LPAREN' &&
              (this.peek().type === 'COMMA' || this.peek().type === 'RBRACKET' || this.peek().type === 'NEWLINE')) {
            if (isReservedRandName(this.curr().text)) {
              this.report(`'${this.curr().text}' degisken adi olarak kullanilamaz!`, this.curr());
            }
            this.advance();
          } else {
            this.parseExpr();
          }
          while (this.curr().type === 'NEWLINE') this.advance();
          if (this.curr().type === 'COMMA') this.advance();
          else break;
        }
      }
      while (this.curr().type === 'NEWLINE') this.advance();
      if (this.curr().type !== 'RBRACKET') {
        throw new ParseError("Liste sonunda ']' bekleniyordu", this.curr());
      }
      this.advance();
      return { kind: 'LIST', tok };
    }
    if (tok.type === 'IDENT') {
      const name = tok.text;
      this.advance();
      if (this.curr().type === 'LPAREN') {
        if (name === 'add') return this.parseListMutCall('add');
        if (name === 'del') return this.parseListMutCall('del');
        this.advance();
        const args = [];
        if (this.curr().type !== 'RPAREN') {
          while (true) {
            args.push(this.parseExpr());
            if (this.curr().type === 'COMMA') this.advance();
            else break;
          }
        }
        if (this.curr().type !== 'RPAREN') {
          throw new ParseError("Fonksiyon cagrisinda ')' eksik", this.curr());
        }
        this.advance();

        if (args.length > 255) {
          this.report('En fazla 255 arguman verilebilir!', tok);
        }
        if (name === 'write' || name === 'a') {
          return { kind: name === 'a' ? 'ANY' : 'NULL', tok };
        }
        if (name === 'sleep') {
          if (args.length !== 1) {
            this.report('sleep() tam olarak 1 sayi argumani bekler!', tok);
          } else if (args[0].kind === 'STR' || args[0].kind === 'BOOL' || args[0].kind === 'LIST') {
            this.report('sleep() sadece sayi (milisaniye) kabul eder!', args[0].tok);
          }
          return { kind: 'NULL', tok };
        }
        if (name === 'color') {
          if (args.length !== 1) {
            this.report('color() tam olarak 1 renk adi bekler!', tok);
          } else if (args[0].kind === 'NUM' || args[0].kind === 'BOOL' || args[0].kind === 'LIST') {
            this.report('color() sadece renk adi (metin) kabul eder!', args[0].tok);
          } else if (args[0].kind === 'STR' && typeof args[0].strVal === 'string') {
            const cname = args[0].strVal.toLowerCase();
            if (!VALID_COLORS.has(cname)) {
              this.report(`Bilinmeyen renk '${args[0].strVal}'`, args[0].tok);
            }
          }
          return { kind: 'NULL', tok };
        }
        const rcount = parseRandCount(name);
        if (rcount === -2) {
          this.report('Gecersiz rand sayisi!', tok);
          return { kind: 'ANY', tok };
        }
        if (rcount >= 0) {
          if (args.length !== 2) {
            this.report(`${name}(min, max) 2 sayi bekler!`, tok);
          } else {
            for (const a of args) {
              if (a.kind === 'STR' || a.kind === 'BOOL' || a.kind === 'LIST') {
                this.report('rand sadece sayi araligi kabul eder!', a.tok);
              }
            }
          }
          return { kind: rcount === 0 ? 'NUM' : 'LIST', tok };
        }
        this.report(`Tanimsiz fonksiyon '${name}'`, tok);
        return { kind: 'ANY', tok };
      }

      if (isReservedRandName(name)) {
        this.report(`'${name}' degisken adi olarak kullanilamaz!`, tok);
      } else if (!this.definedVars.has(name)) {
        this.report(`Tanimsiz degisken '${name}'`, tok);
      }
      return { kind: 'ANY', tok };
    }

    throw new ParseError(`Gecersiz sozdizimi '${tok.text}'`, tok);
  }
}

function isDsDoc(doc) {
  return doc && (doc.languageId === 'dscript' || doc.fileName.toLowerCase().endsWith('.ds'));
}

function findDsExe(filePath) {
  const candidates = [
    'C:\\Program Files\\DScript\\ds.exe',
    path.join(process.env.LOCALAPPDATA || '', 'DScript', 'ds.exe'),
    path.join(path.dirname(filePath), 'ds.exe')
  ];
  for (const p of candidates) {
    if (p && fs.existsSync(p)) return p;
  }
  return 'ds.exe';
}

function applyDecorations(editor, tokens, commentRanges, decos) {
  if (!editor) return;
  const falseRanges = [];
  const trueRanges = [];
  const strRanges = [];
  const kwRanges = [];
  const fnRanges = [];
  const colorFnRanges = [];
  const numRanges = [];

  for (let idx = 0; idx < tokens.length; idx++) {
    const t = tokens[idx];
    const r = new vscode.Range(t.line, t.col, t.line, t.endCol);
    if (t.type === 'FALSE_KW') falseRanges.push(r);
    else if (t.type === 'TRUE_KW') trueRanges.push(r);
    else if (t.type === 'STRING') strRanges.push(r);
    else if (
      t.type === 'IF_KW' || t.type === 'ELSE_KW' || t.type === 'REPEAT_KW' ||
      t.type === 'WHILE_KW' || t.type === 'AND_KW' || t.type === 'OR_KW'
    ) {
      kwRanges.push(r);
    } else if (t.type === 'NUMBER') {
      numRanges.push(r);
    } else if (t.type === 'IDENT') {
      const next = tokens[idx + 1];
      if (t.text === 'color') {
        colorFnRanges.push(r);
      } else if (
        t.text === 'write' || t.text === 'sleep' || t.text === 'add' ||
        t.text === 'del' || parseRandCount(t.text) >= 0
      ) {
        fnRanges.push(r);
      } else if (t.text === 'a' && next && next.type === 'LPAREN') {
        fnRanges.push(r);
      }
    }
  }

  editor.setDecorations(decos.falseDeco, falseRanges);
  editor.setDecorations(decos.trueDeco, trueRanges);
  editor.setDecorations(decos.strDeco, strRanges);
  editor.setDecorations(decos.kwDeco, kwRanges);
  editor.setDecorations(decos.fnDeco, fnRanges);
  editor.setDecorations(decos.colorFnDeco, colorFnRanges);
  editor.setDecorations(decos.numDeco, numRanges);
  editor.setDecorations(decos.commentDeco, commentRanges);
}

function updateDocument(doc, collection, decos, statusItem) {
  if (!isDsDoc(doc)) return;
  const diagnostics = [];
  const commentRanges = [];
  const tokens = tokenize(doc.getText(), diagnostics, commentRanges);
  const analyzer = new Analyzer(tokens, diagnostics);
  analyzer.analyzeAll();
  collection.set(doc.uri, diagnostics);

  for (const editor of vscode.window.visibleTextEditors) {
    if (editor.document.uri.toString() === doc.uri.toString()) {
      applyDecorations(editor, tokens, commentRanges, decos);
    }
  }

  const active = vscode.window.activeTextEditor;
  if (active && active.document.uri.toString() === doc.uri.toString()) {
    statusItem.text = diagnostics.length === 0
      ? '$(check) DScript'
      : `$(error) DScript (${diagnostics.length})`;
    statusItem.show();
  }
}

function activate(context) {
  const collection = vscode.languages.createDiagnosticCollection('dscript');
  const statusItem = vscode.window.createStatusBarItem(vscode.StatusBarAlignment.Right, 100);
  const decos = {
    falseDeco: vscode.window.createTextEditorDecorationType({ color: '#FF4D4D' }),
    trueDeco: vscode.window.createTextEditorDecorationType({ color: '#22C55E' }),
    strDeco: vscode.window.createTextEditorDecorationType({ color: '#38BDF8' }),
    kwDeco: vscode.window.createTextEditorDecorationType({ color: '#C084FC' }),
    fnDeco: vscode.window.createTextEditorDecorationType({ color: '#FACC15' }),
    colorFnDeco: vscode.window.createTextEditorDecorationType({ color: '#15803D' }),
    numDeco: vscode.window.createTextEditorDecorationType({ color: '#FB923C' }),
    commentDeco: vscode.window.createTextEditorDecorationType({ color: '#6B7280', fontStyle: 'italic' })
  };

  const runCmd = vscode.commands.registerCommand('dscript.runFile', async () => {
    const editor = vscode.window.activeTextEditor;
    if (!editor || !isDsDoc(editor.document)) {
      vscode.window.showErrorMessage('Calistirmak icin bir .ds dosyasi acin.');
      return;
    }
    if (editor.document.isDirty) {
      await editor.document.save();
    }
    const filePath = editor.document.fileName;
    const exePath = findDsExe(filePath);

    let terminal = vscode.window.terminals.find((t) => t.name === 'DScript' && t.exitStatus === undefined);
    if (!terminal) {
      terminal = vscode.window.createTerminal('DScript');
    }
    terminal.show(true);

    const shell = (vscode.env.shell || '').toLowerCase();
    if (shell.includes('cmd')) {
      terminal.sendText(`"${exePath}" "${filePath}"`);
    } else if (shell.includes('bash')) {
      terminal.sendText(`"${exePath.replace(/\\/g, '/')}" "${filePath.replace(/\\/g, '/')}"`);
    } else {
      terminal.sendText(`& "${exePath}" "${filePath}"`);
    }
  });

  context.subscriptions.push(
    collection, statusItem, runCmd,
    decos.falseDeco, decos.trueDeco, decos.strDeco,
    decos.kwDeco, decos.fnDeco, decos.colorFnDeco,
    decos.numDeco, decos.commentDeco
  );

  vscode.workspace.textDocuments.forEach((doc) => updateDocument(doc, collection, decos, statusItem));

  context.subscriptions.push(
    vscode.workspace.onDidOpenTextDocument((doc) => updateDocument(doc, collection, decos, statusItem)),
    vscode.workspace.onDidChangeTextDocument((e) => updateDocument(e.document, collection, decos, statusItem)),
    vscode.workspace.onDidCloseTextDocument((doc) => collection.delete(doc.uri)),
    vscode.window.onDidChangeActiveTextEditor((editor) => {
      if (editor && isDsDoc(editor.document)) {
        updateDocument(editor.document, collection, decos, statusItem);
      } else {
        statusItem.hide();
      }
    })
  );
}

function deactivate() {}

module.exports = { activate, deactivate };
'@

$vsixPath = Join-Path $env:TEMP "dscript-lang-0.8.0.vsix"
if (Test-Path $vsixPath) { Remove-Item $vsixPath -Force }

$zip = [System.IO.Compression.ZipFile]::Open($vsixPath, [System.IO.Compression.ZipArchiveMode]::Create)
function Add-ZipText($zipObj, $entryName, $content) {
    $entry = $zipObj.CreateEntry($entryName)
    $stream = $entry.Open()
    $writer = New-Object System.IO.StreamWriter($stream, $utf8NoBom)
    $writer.Write($content)
    $writer.Dispose()
    $stream.Dispose()
}
function Add-ZipBytes($zipObj, $entryName, [byte[]]$bytes) {
    $entry = $zipObj.CreateEntry($entryName)
    $stream = $entry.Open()
    $stream.Write($bytes, 0, $bytes.Length)
    $stream.Dispose()
}

Add-ZipText $zip "[Content_Types].xml" $contentTypesXml
Add-ZipText $zip "extension.vsixmanifest" $vsixManifest
Add-ZipText $zip "extension/package.json" $packageJson
Add-ZipText $zip "extension/language-configuration.json" $langConfig
Add-ZipText $zip "extension/syntaxes/dscript.tmLanguage.json" $tmLanguage
Add-ZipText $zip "extension/extension.js" $extensionJs
Add-ZipBytes $zip "extension/icons/ds-icon.png" $iconBytes
$zip.Dispose()

$oldDirs = Get-ChildItem -Path $extRoot -Directory -ErrorAction SilentlyContinue | Where-Object {
    $_.Name -like "dscript*" -or $_.Name -like "*.dscript-lang*"
}
foreach ($d in $oldDirs) {
    Remove-Item -Path $d.FullName -Recurse -Force -ErrorAction SilentlyContinue
}

$codeCmd = @(
    (Get-Command code.cmd -ErrorAction SilentlyContinue | Select-Object -ExpandProperty Source -ErrorAction SilentlyContinue),
    (Join-Path $env:LOCALAPPDATA "Programs\Microsoft VS Code\bin\code.cmd"),
    (Join-Path $env:ProgramFiles "Microsoft VS Code\bin\code.cmd"),
    (Join-Path ${env:ProgramFiles(x86)} "Microsoft VS Code\bin\code.cmd")
) | Where-Object { $_ -and (Test-Path $_) } | Select-Object -First 1

if ($codeCmd) {
    & $codeCmd --uninstall-extension dscript.dscript-lang 2>$null | Out-Null
    & $codeCmd --install-extension $vsixPath --force
    if ($LASTEXITCODE -eq 0) {
        Write-Host "[OK] DScript VS Code eklentisi kuruldu!" -ForegroundColor Green
    } else {
        Write-Host "[HATA] code --install-extension basarisiz oldu." -ForegroundColor Red
    }
} else {
    $fallbackDir = Join-Path $extRoot "dscript.dscript-lang-0.8.0"
    $tmpExtract = Join-Path $env:TEMP "dscript_extract"
    if (Test-Path $tmpExtract) { Remove-Item $tmpExtract -Recurse -Force }
    [System.IO.Compression.ZipFile]::ExtractToDirectory($vsixPath, $tmpExtract)
    Copy-Item (Join-Path $tmpExtract "extension") $fallbackDir -Recurse -Force
    Write-Host "[OK] Klasore kuruldu: $fallbackDir" -ForegroundColor Green
}

Write-Host "VS Code'da pencereyi yenileyin (Ctrl+Shift+P -> Reload Window)." -ForegroundColor Cyan