# Analisador Semântico para uma adaptação/convenção da Linguagem TONTO

Analisador léxico, sintático e semântico para a linguagem **TONTO** (*Textual Ontology Language*), desenvolvido em **C++17**, **Flex** e **Bison**.

O projeto realiza a verificação formal de modelos ontológicos, identificando **Padrões de Projeto Ontológicos (ODPs)** canônicos, validando restrições estruturais entre estereótipos e aplicando técnicas de **sobrecarga** e **coerção** para diagnóstico e continuidade da análise.

---

 ![arquitetura_do_analisador_semantico](image.png)
 obs:. "imagem meramente ilustrativa gerada pela IA"


## 1. Arquitetura do Projeto

O compilador foi projetado seguindo princípios de **Orientação a Objetos** e separação de responsabilidades:

* **`lexer.l` (Flex):** Tokenização do código-fonte TONTO, reconhecimento de estereótipos de classes e relações, cardinalidades, símbolos de associação/agregação/composição e rastreamento de linha/coluna.
* **`parser.y` (Bison):** Análise sintática e construção da **Árvore Sintática Abstrata (AST)** desacoplada das regras semânticas.
* **`ast.h` / `ast.cpp`:** Hierarquia polimórfica de nós da AST (`ProgramNode`, `ClassNode`, `GensetNode`, `RelationNode`, `AttributeNode`, `PackageNode`, `EnumNode`, `DatatypeNode`) utilizando o padrão **Visitor** (`AstVisitor`).
* **`symbol_table.h` / `symbol_table.cpp`:** Tabela de símbolos semântica que armazena pacotes, classes, hierarquias de especialização (`specializes`), conjuntos de generalização (`genset`) e relações tipadas, oferecendo consultas ontológicas (busca de ancestrais `kind`, fases irmãs e relações incidentes).
* **`semantic_analyzer.h` / `semantic_analyzer.cpp`:** Motor de análise semântica que popula a tabela de símbolos via Visitor e avalia regras modulares por meio do padrão **Strategy** (`IPatternRule`).
* **`error_handler.h` / `error_handler.cpp`:** Gerenciador centralizado de diagnósticos léxicos, sintáticos e semânticos, registrando **sobrecargas** (padrões parciais) e **coerções** aplicadas.
* **`main.cpp`:** Ponto de entrada que orquestra a leitura dos arquivos `.tonto`, a geração da AST, a análise semântica e a emissão do relatório final.
* **`makefile`:** Automação de build, limpeza e execução em C++17.

---

## 2. Padrões de Projeto Ontológicos e Restrições Verificadas

O analisador verifica a presença e a integridade estrutural dos seis padrões canônicos previstos na especificação:

| Padrão | Estrutura Canônica Esperada | Restrições Validadas |
| :--- | :--- | :--- |
| **Subkind Pattern** | `kind` + $\ge 2$ `subkind` especializando o `kind` + `genset` com `general` e `specifics` | Não existem `subkind`s sem classe-mãe/ancestral do tipo `kind`. O qualificador `complete` é opcional no `genset`. |
| **Role Pattern** | `kind` + $\ge 2$ `role` especializando o `kind` + `genset` | Não existem `role`s sem classe-mãe/ancestral do tipo `kind`. O qualificador `disjoint` não se aplica a `genset` de `role`s. |
| **Phase Pattern** | `kind` + $\ge 2$ `phase` especializando o `kind` + `genset` com `disjoint` | Toda `phase` exige uma classe-mãe/ancestral `kind`, ao menos uma classe irmã `phase` e `disjoint` obrigatório no `genset`. |
| **Relator Pattern** | `relator` conectado a $\ge 2$ relações `@mediation` e $\ge 1$ relação `@material` | `relator`s sempre exigem pelo menos duas mediações (`@mediation`) e uma relação material (`@material`). |
| **Mode Pattern** | `mode` com relações `@characterization` e `@externalDependence` | `mode`s sempre requerem tanto `@characterization` quanto `@externalDependence`. |
| **RoleMixin Pattern** | `roleMixin` especializado por `role`s de `kind`s distintos + `genset` | `roleMixin`s exigem `role`s que herdem de classes `kind` diferentes, agrupados em um `genset`. |

---

## 3. Tratamento de Erros: Sobrecarga e Coerção

Para evitar que falhas estruturais interrompam a verificação do restante da ontologia e para fornecer retorno claro ao usuário:

* **Sobrecarga Semântica:** Quando uma estrutura apresenta elementos de um padrão ontológico, mas está incompleta ou viola alguma restrição (por exemplo, uma `phase` sem irmã, um `relator` sem `@material` ou um `genset` de `role`s marcado como `disjoint`), o analisador classifica a ocorrência como **Padrão Incompleto Identificado por Sobrecarga** e detalha os elementos ausentes ou inconsistentes.
* **Coerção Estrutural:** Diante de omissões ou inconsistências recuperáveis, o analisador aplica ajustes internos controlados na tabela de símbolos (como inferência de `genset` ausente, ajuste do modificador `disjoint` ou registro sintético de relações `@material`, `@characterization` e `@externalDependence`), registrando cada intervenção na seção de diagnósticos do relatório para que a análise prossiga.

---

## 4. Como Compilar e Executar

### Pré-requisitos
* Compilador C++ com suporte a **C++17** (`g++`)
* **Flex** (`flex`)
* **Bison** (`bison`)
* **Make** (`make`)

### Comandos via Terminal

```bash
# Compilar o projeto
make

# Compilar e executar com o arquivo de padrões completos (exemplo.tonto)
make run

# Executar manualmente passando um ou mais arquivos .tonto
./analisador_semantico_tonto exemplo.tonto
./analisador_semantico_tonto teste_sobrecarga_coercao.tonto

# Limpar arquivos gerados na compilação
make clean
```

---

## 5. Formato da Saída do Analisador

Ao processar um arquivo `.tonto`, o analisador exibe um relatório estruturado em três seções:

1. **`[1] PADROES COMPLETOS IDENTIFICADOS`:** Lista os padrões canônicos integralmente satisfeitos e a linha correspondente.
2. **`[2] PADROES INCOMPLETOS IDENTIFICADOS POR SOBRECARGA`:** Lista os padrões parcialmente reconhecidos e especifica o que falta ou diverge da regra.
3. **`[3] DIAGNOSTICOS, COERCOES E ERROS`:** Apresenta erros léxicos/sintáticos/semânticos, avisos de sobrecarga, coerções aplicadas com sugestões de correção e o resumo numérico final.

