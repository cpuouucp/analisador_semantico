%{
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include "ast.h"
#include "error_handler.h"
#include "tokens.h"

extern ErrorHandler* g_error_handler;

static int g_line = 1;
static int g_col  = 1;

static void advance_col(int n) {
    g_col += n;
}

static void next_line() {
    g_line++;
    g_col = 1;
}

int get_current_line() {
    return g_line;
}

static void report_lex_err(const std::string& msg, const std::string& hint = "") {
    if (g_error_handler) {
        g_error_handler->reportLexicalError(g_line, g_col, msg, hint);
    } else {
        std::fprintf(stderr, "Erro lexico (linha %d, col %d): %s\n", g_line, g_col, msg.c_str());
    }
}
%}

%option noyywrap

%%

"//".* {
    advance_col(yyleng);
}

"/*" {
    int c;
    advance_col(2);
    while ((c = yyinput()) != 0) {
        if (c == '\n') {
            next_line();
        } else if (c == '*') {
            int nxt = yyinput();
            if (nxt == '/') {
                advance_col(2);
                break;
            } else {
                if (nxt != 0) unput(nxt);
                advance_col(1);
            }
        } else {
            advance_col(1);
        }
    }
}

[ \t\r]+ {
    advance_col(yyleng);
}

\n {
    next_line();
}

"package"     { advance_col(yyleng); return TOKEN_PACKAGE; }
"import"      { advance_col(yyleng); return TOKEN_IMPORT; }
"enum"        { advance_col(yyleng); return TOKEN_ENUM; }
"datatype"    { advance_col(yyleng); return TOKEN_DATATYPE; }
"genset"      { advance_col(yyleng); return TOKEN_GENSET; }
"specializes" { advance_col(yyleng); return TOKEN_SPECIALIZES; }
"relation"    { advance_col(yyleng); return TOKEN_RELATION; }
"where"       { advance_col(yyleng); return TOKEN_WHERE; }
"general"     { advance_col(yyleng); return TOKEN_GENERAL; }
"specifics"   { advance_col(yyleng); return TOKEN_SPECIFICS; }
"disjoint"    { advance_col(yyleng); return TOKEN_DISJOINT; }
"overlapping" { advance_col(yyleng); return TOKEN_OVERLAPPING; }
"complete"    { advance_col(yyleng); return TOKEN_COMPLETE; }
"incomplete"  { advance_col(yyleng); return TOKEN_INCOMPLETE; }

"number"|"string"|"boolean"|"date"|"time"|"datetime"|"int" {
    advance_col(yyleng);
    yylval.sval = strdup(yytext);
    return TOKEN_NATIVE_TYPE;
}

"event"|"situation"|"process"|"category"|"mixin"|"phaseMixin"|"roleMixin"|"historicalRoleMixin"|"kind"|"collective"|"quantity"|"quality"|"mode"|"intrisicMode"|"intrinsicMode"|"extrinsicMode"|"subkind"|"phase"|"role"|"historicalRole"|"relator" {
    advance_col(yyleng);
    yylval.sval = strdup(yytext);
    return TOKEN_STEREOTYPE_CLASS;
}

"material"|"derivation"|"comparative"|"mediation"|"characterization"|"externalDependence"|"componentOf"|"memberOf"|"subCollectionOf"|"subQualityOf"|"instantiation"|"termination"|"participational"|"participation"|"historicalDependence"|"creation"|"manifestation"|"bringsAbout"|"triggers"|"composition"|"aggregation"|"inherence"|"value"|"formal"|"constitution" {
    advance_col(yyleng);
    yylval.sval = strdup(yytext);
    return TOKEN_STEREOTYPE_RELATION;
}

"ordered"|"const"|"derived"|"subsets"|"redefines" {
    advance_col(yyleng);
    yylval.sval = strdup(yytext);
    return TOKEN_META_ATTRIBUTE;
}

"{"|"}"|"("|")"|"["|"]"|"*"|"@"|":"|";"|"," {
    advance_col(yyleng);
    return yytext[0];
}

"<>--"|"--<>" {
    advance_col(yyleng);
    return TOKEN_AGGREGATION_SYMBOL;
}

"--" {
    advance_col(yyleng);
    return TOKEN_ASSOCIATION_SYMBOL;
}

"<o>--"|"--<o>" {
    advance_col(yyleng);
    return TOKEN_COMPOSITION_SYMBOL;
}

".." {
    advance_col(yyleng);
    return TOKEN_RANGE;
}

[a-zA-Z]+DataType {
    advance_col(yyleng);
    yylval.sval = strdup(yytext);
    return TOKEN_NEW_TYPE;
}

[0-9]+ {
    advance_col(yyleng);
    yylval.sval = strdup(yytext);
    return TOKEN_NUMBER;
}

[a-zA-Z_]+[0-9]+ {
    advance_col(yyleng);
    yylval.sval = strdup(yytext);
    return TOKEN_INSTANCE_NAME;
}

[A-Z][a-zA-Z_]* {
    advance_col(yyleng);
    yylval.sval = strdup(yytext);
    return TOKEN_CLASS_NAME;
}

[a-zA-Z]+(_[a-zA-Z]+)* {
    advance_col(yyleng);
    yylval.sval = strdup(yytext);
    return TOKEN_NAME;
}

[a-zA-Z_][a-zA-Z0-9_]* {
    report_lex_err(
        std::string("Identificador malformado '") + yytext + "'",
        "Verifique a convencao de identificadores da linguagem TONTO."
    );
    advance_col(yyleng);
}

. {
    report_lex_err(std::string("Caractere invalido '") + yytext + "'");
    advance_col(yyleng);
}

%%