%code requires {
#include "ast.h"
}

%{
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include "ast.h"
#include "error_handler.h"

extern int yylex();
extern int get_current_line();
extern ErrorHandler* g_error_handler;

AstNode* ast_root = nullptr;

void yyerror(const char* s) {
    int line = get_current_line();
    if (g_error_handler) {
        g_error_handler->reportSyntaxError(line, 1, s ? s : "erro sintatico");
    } else {
        std::fprintf(stderr, "Erro sintatico (linha %d): %s\n", line, s ? s : "erro");
    }
}
%}

%defines "tokens.h"

%union {
    char* sval;
    AstNode* node;
}

%token TOKEN_PACKAGE TOKEN_IMPORT TOKEN_ENUM TOKEN_DATATYPE TOKEN_GENSET TOKEN_SPECIALIZES TOKEN_RELATION
%token TOKEN_WHERE TOKEN_GENERAL TOKEN_SPECIFICS
%token TOKEN_DISJOINT TOKEN_OVERLAPPING TOKEN_COMPLETE TOKEN_INCOMPLETE
%token TOKEN_AGGREGATION_SYMBOL TOKEN_ASSOCIATION_SYMBOL TOKEN_COMPOSITION_SYMBOL TOKEN_RANGE

%token <sval> TOKEN_NATIVE_TYPE TOKEN_STEREOTYPE_CLASS TOKEN_STEREOTYPE_RELATION TOKEN_META_ATTRIBUTE
%token <sval> TOKEN_NEW_TYPE TOKEN_NUMBER TOKEN_INSTANCE_NAME TOKEN_CLASS_NAME TOKEN_NAME

%type <sval> nome_pacote tipo_atributo nome_instancia simbolo_relacao
%type <node> programa declaracao_pacote lista_elementos elemento
%type <node> regra_classe lista_classes_mae corpo_classe_opt item_classe
%type <node> atributo relacao_interna relacao_externa relacao_classes
%type <node> regra_enum regra_datatype regra_genset genset_declaracao classes_especializadas

%start programa

%%

programa:
    declaracao_pacote lista_elementos
    {
        ProgramNode* prog = new ProgramNode(get_current_line());
        if ($1) prog->addChild($1);
        if ($2) prog->addChild($2);
        $$ = prog;
        ast_root = $$;
    }
    | lista_elementos
    {
        ProgramNode* prog = new ProgramNode(get_current_line());
        if ($1) prog->addChild($1);
        $$ = prog;
        ast_root = $$;
    }
;

declaracao_pacote:
    TOKEN_PACKAGE nome_pacote
    {
        $$ = new PackageNode($2, false, get_current_line());
        free($2);
    }
    | TOKEN_IMPORT nome_pacote
    {
        $$ = new PackageNode($2, true, get_current_line());
        free($2);
    }
;

nome_pacote:
    TOKEN_NAME { $$ = $1; }
    | TOKEN_CLASS_NAME { $$ = $1; }
;

lista_elementos:
    lista_elementos elemento
    {
        BlockNode* blk = dynamic_cast<BlockNode*>($1);
        if (!blk) {
            blk = new BlockNode(get_current_line());
            if ($1) blk->addChild($1);
        }
        if ($2) blk->addChild($2);
        $$ = blk;
    }
    | /* vazio */
    {
        $$ = new BlockNode(get_current_line());
    }
;

elemento:
    regra_classe      { $$ = $1; }
    | regra_enum      { $$ = $1; }
    | regra_datatype  { $$ = $1; }
    | regra_genset    { $$ = $1; }
    | relacao_externa { $$ = $1; }
    | declaracao_pacote { $$ = $1; }
;

regra_classe:
    TOKEN_STEREOTYPE_CLASS TOKEN_CLASS_NAME
    {
        $$ = new ClassNode($1, $2, get_current_line());
        free($1);
        free($2);
    }
    | TOKEN_STEREOTYPE_CLASS TOKEN_CLASS_NAME '{' corpo_classe_opt '}'
    {
        ClassNode* cls = new ClassNode($1, $2, get_current_line());
        if ($4) cls->addBody($4);
        $$ = cls;
        free($1);
        free($2);
    }
    | TOKEN_STEREOTYPE_CLASS TOKEN_CLASS_NAME TOKEN_SPECIALIZES lista_classes_mae
    {
        ClassNode* cls = new ClassNode($1, $2, get_current_line());
        if ($4) cls->addParentsFrom($4);
        $$ = cls;
        free($1);
        free($2);
    }
    | TOKEN_STEREOTYPE_CLASS TOKEN_CLASS_NAME TOKEN_SPECIALIZES lista_classes_mae '{' corpo_classe_opt '}'
    {
        ClassNode* cls = new ClassNode($1, $2, get_current_line());
        if ($4) cls->addParentsFrom($4);
        if ($6) cls->addBody($6);
        $$ = cls;
        free($1);
        free($2);
    }
;

lista_classes_mae:
    lista_classes_mae ',' TOKEN_CLASS_NAME
    {
        ParentListNode* pl = dynamic_cast<ParentListNode*>($1);
        if (!pl) {
            pl = new ParentListNode(get_current_line());
            if ($1) pl->addParentFromNode($1);
        }
        pl->addParent($3);
        $$ = pl;
        free($3);
    }
    | TOKEN_CLASS_NAME
    {
        ParentListNode* pl = new ParentListNode(get_current_line());
        pl->addParent($1);
        $$ = pl;
        free($1);
    }
;

corpo_classe_opt:
    corpo_classe_opt item_classe
    {
        BlockNode* blk = dynamic_cast<BlockNode*>($1);
        if (!blk) {
            blk = new BlockNode(get_current_line());
            if ($1) blk->addChild($1);
        }
        if ($2) blk->addChild($2);
        $$ = blk;
    }
    | /* vazio */
    {
        $$ = new BlockNode(get_current_line());
    }
;

item_classe:
    atributo          { $$ = $1; }
    | relacao_interna { $$ = $1; }
;

atributo:
    TOKEN_NAME ':' tipo_atributo cardinalidade_opt meta_atributos_opt
    {
        $$ = new AttributeNode($1, $3, get_current_line());
        free($1);
        free($3);
    }
;

tipo_atributo:
    TOKEN_NATIVE_TYPE { $$ = $1; }
    | TOKEN_CLASS_NAME { $$ = $1; }
    | TOKEN_NEW_TYPE { $$ = $1; }
    | TOKEN_NAME { $$ = $1; }
;

meta_atributos_opt:
    '{' lista_meta '}'
    | /* vazio */
;

lista_meta:
    lista_meta TOKEN_META_ATTRIBUTE { free($2); }
    | TOKEN_META_ATTRIBUTE { free($1); }
;

regra_enum:
    TOKEN_ENUM TOKEN_CLASS_NAME '{' lista_instancias '}'
    {
        $$ = new EnumNode($2, get_current_line());
        free($2);
    }
;

lista_instancias:
    lista_instancias ',' nome_instancia { free($3); }
    | nome_instancia { free($1); }
;

nome_instancia:
    TOKEN_INSTANCE_NAME { $$ = $1; }
    | TOKEN_CLASS_NAME { $$ = $1; }
    | TOKEN_NAME { $$ = $1; }
;

regra_datatype:
    TOKEN_DATATYPE TOKEN_NEW_TYPE '{' atributos_opt '}'
    {
        $$ = new DatatypeNode($2, get_current_line());
        free($2);
    }
    | TOKEN_DATATYPE TOKEN_CLASS_NAME '{' atributos_opt '}'
    {
        $$ = new DatatypeNode($2, get_current_line());
        free($2);
    }
    | TOKEN_DATATYPE TOKEN_NAME '{' atributos_opt '}'
    {
        $$ = new DatatypeNode($2, get_current_line());
        free($2);
    }
;

atributos_opt:
    atributos_opt atributo
    | /* vazio */
;

regra_genset:
    genset_declaracao { $$ = $1; }
;

genset_declaracao:
    TOKEN_GENSET TOKEN_CLASS_NAME '{' TOKEN_GENERAL TOKEN_CLASS_NAME TOKEN_SPECIFICS classes_especializadas '}'
    {
        GensetNode* gs = new GensetNode($2, $5, false, false, get_current_line());
        if ($7) gs->addSpecificsFrom($7);
        $$ = gs;
        free($2);
        free($5);
    }
    | TOKEN_DISJOINT TOKEN_COMPLETE TOKEN_GENSET TOKEN_CLASS_NAME '{' TOKEN_GENERAL TOKEN_CLASS_NAME TOKEN_SPECIFICS classes_especializadas '}'
    {
        GensetNode* gs = new GensetNode($4, $7, true, true, get_current_line());
        if ($9) gs->addSpecificsFrom($9);
        $$ = gs;
        free($4);
        free($7);
    }
    | TOKEN_DISJOINT TOKEN_GENSET TOKEN_CLASS_NAME '{' TOKEN_GENERAL TOKEN_CLASS_NAME TOKEN_SPECIFICS classes_especializadas '}'
    {
        GensetNode* gs = new GensetNode($3, $6, true, false, get_current_line());
        if ($8) gs->addSpecificsFrom($8);
        $$ = gs;
        free($3);
        free($6);
    }
    | TOKEN_COMPLETE TOKEN_GENSET TOKEN_CLASS_NAME '{' TOKEN_GENERAL TOKEN_CLASS_NAME TOKEN_SPECIFICS classes_especializadas '}'
    {
        GensetNode* gs = new GensetNode($3, $6, false, true, get_current_line());
        if ($8) gs->addSpecificsFrom($8);
        $$ = gs;
        free($3);
        free($6);
    }
    | TOKEN_GENSET '{' TOKEN_GENERAL TOKEN_CLASS_NAME TOKEN_SPECIFICS classes_especializadas '}'
    {
        GensetNode* gs = new GensetNode("GensetAnonimo", $4, false, false, get_current_line());
        if ($6) gs->addSpecificsFrom($6);
        $$ = gs;
        free($4);
    }
    | TOKEN_DISJOINT TOKEN_COMPLETE TOKEN_GENSET '{' TOKEN_GENERAL TOKEN_CLASS_NAME TOKEN_SPECIFICS classes_especializadas '}'
    {
        GensetNode* gs = new GensetNode("GensetAnonimo", $6, true, true, get_current_line());
        if ($8) gs->addSpecificsFrom($8);
        $$ = gs;
        free($6);
    }
    | TOKEN_DISJOINT TOKEN_GENSET '{' TOKEN_GENERAL TOKEN_CLASS_NAME TOKEN_SPECIFICS classes_especializadas '}'
    {
        GensetNode* gs = new GensetNode("GensetAnonimo", $5, true, false, get_current_line());
        if ($7) gs->addSpecificsFrom($7);
        $$ = gs;
        free($5);
    }
    | TOKEN_COMPLETE TOKEN_GENSET '{' TOKEN_GENERAL TOKEN_CLASS_NAME TOKEN_SPECIFICS classes_especializadas '}'
    {
        GensetNode* gs = new GensetNode("GensetAnonimo", $5, false, true, get_current_line());
        if ($7) gs->addSpecificsFrom($7);
        $$ = gs;
        free($5);
    }
    | TOKEN_DISJOINT TOKEN_COMPLETE TOKEN_GENSET TOKEN_CLASS_NAME TOKEN_WHERE classes_especializadas TOKEN_SPECIALIZES TOKEN_CLASS_NAME
    {
        GensetNode* gs = new GensetNode($4, $8, true, true, get_current_line());
        if ($6) gs->addSpecificsFrom($6);
        $$ = gs;
        free($4);
        free($8);
    }
    | TOKEN_DISJOINT TOKEN_GENSET TOKEN_CLASS_NAME TOKEN_WHERE classes_especializadas TOKEN_SPECIALIZES TOKEN_CLASS_NAME
    {
        GensetNode* gs = new GensetNode($3, $7, true, false, get_current_line());
        if ($5) gs->addSpecificsFrom($5);
        $$ = gs;
        free($3);
        free($7);
    }
    | TOKEN_COMPLETE TOKEN_GENSET TOKEN_CLASS_NAME TOKEN_WHERE classes_especializadas TOKEN_SPECIALIZES TOKEN_CLASS_NAME
    {
        GensetNode* gs = new GensetNode($3, $7, false, true, get_current_line());
        if ($5) gs->addSpecificsFrom($5);
        $$ = gs;
        free($3);
        free($7);
    }
    | TOKEN_GENSET TOKEN_CLASS_NAME TOKEN_WHERE classes_especializadas TOKEN_SPECIALIZES TOKEN_CLASS_NAME
    {
        GensetNode* gs = new GensetNode($2, $6, false, false, get_current_line());
        if ($4) gs->addSpecificsFrom($4);
        $$ = gs;
        free($2);
        free($6);
    }
;

classes_especializadas:
    classes_especializadas ',' TOKEN_CLASS_NAME
    {
        SpecificListNode* sl = dynamic_cast<SpecificListNode*>($1);
        if (!sl) {
            sl = new SpecificListNode(get_current_line());
            if ($1) sl->addSpecificFromNode($1);
        }
        sl->addSpecific($3);
        $$ = sl;
        free($3);
    }
    | TOKEN_CLASS_NAME
    {
        SpecificListNode* sl = new SpecificListNode(get_current_line());
        sl->addSpecific($1);
        $$ = sl;
        free($1);
    }
;

relacao_interna:
    '@' TOKEN_STEREOTYPE_RELATION cardinalidade_opt simbolo_relacao cardinalidade_opt TOKEN_CLASS_NAME
    {
        $$ = new RelationNode($2, "", $6, "", true, get_current_line());
        free($2);
        free($4);
        free($6);
    }
    | '@' TOKEN_STEREOTYPE_RELATION cardinalidade_opt simbolo_relacao TOKEN_NAME simbolo_relacao cardinalidade_opt TOKEN_CLASS_NAME
    {
        $$ = new RelationNode($2, "", $8, $5, true, get_current_line());
        free($2);
        free($4);
        free($5);
        free($6);
        free($8);
    }
;

relacao_externa:
    '@' TOKEN_STEREOTYPE_RELATION TOKEN_RELATION relacao_classes
    {
        RelationNode* rel = dynamic_cast<RelationNode*>($4);
        if (rel) rel->setStereotype($2);
        $$ = rel;
        free($2);
    }
    | '@' TOKEN_STEREOTYPE_RELATION TOKEN_NAME relacao_classes
    {
        RelationNode* rel = dynamic_cast<RelationNode*>($4);
        if (rel) {
            rel->setStereotype($2);
            if (rel->getRelationName().empty()) rel->setRelationName($3);
        }
        $$ = rel;
        free($2);
        free($3);
    }
    | '@' TOKEN_STEREOTYPE_RELATION relacao_classes
    {
        RelationNode* rel = dynamic_cast<RelationNode*>($3);
        if (rel) rel->setStereotype($2);
        $$ = rel;
        free($2);
    }
;

relacao_classes:
    TOKEN_CLASS_NAME cardinalidade_opt simbolo_relacao cardinalidade_opt TOKEN_CLASS_NAME
    {
        $$ = new RelationNode("", $1, $5, "", false, get_current_line());
        free($1);
        free($3);
        free($5);
    }
    | TOKEN_CLASS_NAME cardinalidade_opt simbolo_relacao TOKEN_NAME simbolo_relacao cardinalidade_opt TOKEN_CLASS_NAME
    {
        $$ = new RelationNode("", $1, $7, $4, false, get_current_line());
        free($1);
        free($3);
        free($4);
        free($5);
        free($7);
    }
;

cardinalidade_opt:
    '[' TOKEN_NUMBER ']' { free($2); }
    | '[' TOKEN_NUMBER TOKEN_RANGE '*' ']' { free($2); }
    | '[' '*' TOKEN_RANGE TOKEN_NUMBER ']' { free($4); }
    | '[' TOKEN_NUMBER TOKEN_RANGE TOKEN_NUMBER ']' { free($2); free($4); }
    | '[' '*' TOKEN_RANGE '*' ']'
    | '[' '*' ']'
    | '[' ']'
    | /* vazio */
;

simbolo_relacao:
    TOKEN_AGGREGATION_SYMBOL { $$ = strdup("aggregation"); }
    | TOKEN_ASSOCIATION_SYMBOL { $$ = strdup("association"); }
    | TOKEN_COMPOSITION_SYMBOL { $$ = strdup("composition"); }
;

%%