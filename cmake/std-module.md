# Fallback do módulo `std`

O CMake usa `cmake/std.cppm` quando o teste de `import std` falha. O manifesto
`libstdc++.modules.json` continua apontando para a cópia da interface no
diretório de build. `std_module_initializer` fornece o objeto de inicialização.
Os headers da biblioteca são inclusões textuais no fragmento global. O build
gera o BMI do módulo nomeado, sem header units nem PCH.

A interface parte de [std.cc.in][cpp] e [std-clib.cc.in][c] da libstdc++ 15.2.
Ela reexporta as declarações originais de C++ e as APIs C no namespace `std`.
As licenças do código adaptado estão em [licenses](licenses/).

## Cobertura validada

[std-symbols.txt](../std-symbols.txt) registra 180 nomes qualificados nas fontes
C++ do projeto, incluindo headers, interfaces, templates, testes e exemplos.
O inventário exclui a interface que declara as exportações e os testes que
verificam o próprio inventário. Para atualizá-lo na raiz do projeto:

```sh
rg --hidden --no-filename -o --pcre2 \
    -g '*.{cpp,cc,cxx,h,hpp,hxx,cppm,ixx,inl,tpp,ipp}' \
    -g '!.git/**' -g '!cmake/std.cppm' -g '!tests/std_module/**' \
    '\bstd(?:\s*::\s*[a-zA-Z_]\w*)+' \
    | sed -E 's/[[:space:]]+//g' \
    | sort -u > std-symbols.txt
```

`std_module_inventory` usa somente `import std;` para compilar e exercitar
os 178 nomes disponíveis. O teste resolve os nomes de membros pelos tipos
originais, usa conceitos em contexto de restrição e instancia templates.
Também exercita APIs implícitas e sobrecargas, incluindo `typeid`,
`std::type_info`, structured bindings, os literais `s`, `sv` e `i`, ADL em
operadores de ranges e comparações de iteradores.

Uma unidade de auditoria gerada a partir da interface pré-processada
validou a resolução de 2.377 nomes de exportação distintos com
`import std;`.

A comparação também usou o AST dos headers da libstdc++ 14 para localizar
declarações que o modelo da versão 15.2 não exportava. Os ajustes incluem
as constantes de `std::regex_constants`, os operadores de composição no
namespace de implementação dos adaptadores de ranges, traits disponíveis
por builtins individuais e APIs legadas que a libstdc++ 14 ainda declara.

`std_module_coexistence` compila includes antes e depois do import em duas
unidades de tradução. O teste passa `std::string` e `std::filesystem::path`
pela fronteira entre os objetos, compara os endereços das funções de I/O C
expostas pelos headers e pelo módulo e verifica que `off_t` tem 64 bits.
A configuração local usa `_GLIBCXX_USE_CXX11_ABI=1`, `_FILE_OFFSET_BITS=64`
e as definições do Poco. O teste roda em Debug e Release, incluindo
`_FORTIFY_SOURCE=3` com otimização em Release.

## Disponibilidade com Clang 23.1.2 e libstdc++ 14

| API | Disponibilidade |
| --- | --- |
| `std::out_ptr`, `std::views::join_with` | Referências do inventário em ramos condicionais. Os headers fornecem ambas em C++23. Em C++20 as declarações e as macros de disponibilidade estão ausentes. |
| `std::ranges::range_common_reference_t` | O modelo da 15.2 exporta o alias. Os headers da 14 testados não o declaram em C++20 nem em C++23. |
| `std::is_corresponding_member`, `std::is_pointer_interconvertible_with_class` | A implementação da libstdc++ depende de builtins de membro que este Clang não oferece. Os traits correspondentes usam outros builtins e são exportados. |
| `std::expected`, `std::print`, `std::spanstream`, adaptadores de ranges posteriores a C++20 | Dependem da implementação e do modo de linguagem. Os guardas da interface incluem as famílias somente quando os headers sinalizam suporte. |
| Macros de headers, como `assert`, `offsetof` e `__cpp_lib_*` | O módulo nomeado exporta declarações. Para consultar macros de disponibilidade, use `#include <version>`. |

A política de execução segue o modelo da libstdc++ 15.2 com o backend
serial no módulo, mantendo `std::execution` disponível sem uma dependência
de link do TBB. O teste de coexistência com `<execution>` usa a política
`seq`.

## Verificação local

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug \
    -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_C_COMPILER=clang
cmake --build build --clean-first
ctest --test-dir build -R '^std_module_' --output-on-failure
clangd --check=tests/std_module/inventory.cpp --compile-commands-dir=build
```

Use o clangd da mesma versão do compilador. A base de compilação do CMake
gerada pelo build contém o caminho do BMI. Em `--check`, mensagens
`tweak: ExpandDeducedType` e `tweak: ExtractFunction` podem aparecer no
teste das ações de edição. Os diagnósticos do parser e do compilador são
reportados separadamente.

[cpp]: https://raw.githubusercontent.com/gcc-mirror/gcc/releases/gcc-15.2.0/libstdc%2B%2B-v3/src/c%2B%2B23/std.cc.in
[c]: https://raw.githubusercontent.com/gcc-mirror/gcc/releases/gcc-15.2.0/libstdc%2B%2B-v3/src/c%2B%2B23/std-clib.cc.in
