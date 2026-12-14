# Classes otimizadas — versão didática

Esta pasta contém as mesmas seis classes de negócio usadas pelo Gestor Integrado de Imóveis, organizadas para leitura e estudo.

## O que foi simplificado

- Buscas e verificação de conflitos usam laços `for` explícitos, em vez de expressões com *lambdas* e algoritmos que escondem a lógica.
- Construtores de `Hospede` e `Reserva` usam listas de inicialização: cada valor recebido vai diretamente para o atributo correspondente.
- Todos os arquivos usam `using namespace std;`, para deixar os exemplos mais curtos durante o estudo.
- Os comentários explicam as regras que importam: validação de data, conflito, comissão, taxa de limpeza, CSV e importação.

## Como ler as classes

1. `data.hpp`: uma data válida e cálculo de dias/noites.
2. `hospede.hpp`: dados simples de quem fará a reserva.
3. `reserva.hpp`: período, hóspede, plataforma e valores.
4. `imovel.hpp`: imóvel e verificação de sobreposição de reservas.
5. `plataforma.hpp`: cálculo de preço para Reserva Direta, Airbnb e Booking.
6. `utilitarios_csv.hpp`: leitura e escrita de textos, números e campos CSV.
7. `gerenciador_canais.hpp`: lista de imóveis, reservas, relatórios e importação/exportação usando os utilitários CSV.

Entre `gerenciador_canais.hpp` e `utilitarios_csv.hpp`, as bibliotecas foram reduzidas ao mínimo necessário para manter os recursos: `<fstream>`, `<iomanip>`, `<memory>`, `<sstream>`, `<stdexcept>`, `<string>` e `<vector>`. A única biblioteca que pode parecer mais avançada é `<memory>`; ela é usada somente para guardar plataformas diferentes com segurança, sem precisar apagar ponteiros manualmente.

O arquivo `gerenciador_canais.hpp` ficou menor porque as tarefas repetitivas de CSV foram movidas para `utilitarios_csv.hpp`. Leia primeiro os utilitários e depois o gerenciador: cada função tem um comentário curto que explica sua responsabilidade.

Os arquivos são compatíveis com a pasta `classes/` do projeto. Para estudar, comece pelos quatro primeiros; o gerenciador reúne as funcionalidades de maior porte.
