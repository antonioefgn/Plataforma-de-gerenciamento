# Gestor Integrado de Imóveis

Aplicação desktop em **C++17 e Qt 6** para administrar imóveis, hóspedes e reservas de diferentes canais. O sistema impede reservas sobrepostas, calcula faturamento bruto e líquido e guarda os dados automaticamente entre execuções.

> Este documento é o manual de instalação e uso destinado a quem irá executar ou avaliar o sistema.

## Funcionalidades

- Cadastro, alteração e exclusão de imóveis, incluindo endereço, capacidade, descrição e foto.
- Cadastro, alteração e exclusão de hóspedes.
- Registro de reservas por **Reserva Direta**, **Airbnb** ou **Booking**.
- Detecção de conflito de datas (overbooking) por imóvel.
- Calendário com check-in, check-out e dias ocupados destacados.
- Importação de reservas externas a partir de arquivo texto separado por `;`.
- Relatórios de faturamento por imóvel, plataforma e total.
- Exportação de reservas para CSV compatível com Excel.
- Persistência automática dos imóveis, reservas, hóspedes e fotos.

## Requisitos

Para compilar o programa, instale:

- Compilador compatível com C++17 (GCC, Clang ou MSVC);
- [CMake](https://cmake.org/) 3.16 ou superior;
- Qt 6 com o módulo **Widgets**;
- Opcional: Qt Creator, para abrir, compilar e executar pela interface gráfica.

O executável não requer banco de dados nem conexão com a internet.

## Instalação e execução

### Opção 1 — Qt Creator (recomendada)

1. Abra o arquivo `CMakeLists.txt` no Qt Creator.
2. Quando solicitado, escolha um *kit* com **Qt 6** e compilador C++17.
3. Aguarde o CMake configurar o projeto.
4. Use **Build > Build Project** (ou `Ctrl+B`).
5. Use **Run > Run** (ou `Ctrl+R`) para iniciar o Gestor de Imóveis.

### Opção 2 — terminal

Na pasta raiz do projeto, execute:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Em Linux/macOS, o programa normalmente estará em `build/GestorImoveis`. Em Windows, procure `GestorImoveis.exe` dentro da pasta de configuração criada pelo CMake.

> Se o Qt não for localizado pelo CMake, informe o caminho da instalação com `-DCMAKE_PREFIX_PATH=/caminho/para/Qt/6.x/<kit>`.

## Gerar um pacote para outro computador

O projeto inclui scripts de distribuição para as duas plataformas. Eles geram
uma versão **Release**, executável e um pacote na pasta `dist/`. No Linux, o
pacote também instala o atalho **Gestor de Imóveis** no menu de aplicativos.

### Linux

Em uma distribuição Debian/Ubuntu com Qt 6, CMake e compilador instalados:

```bash
chmod +x scripts/gerar-pacote-linux.sh
./scripts/gerar-pacote-linux.sh
```

São criados um `.deb` e um `.tar.gz` em `dist/linux`. Para instalar o pacote
Debian/Ubuntu, use:

```bash
sudo apt install ./dist/linux/GestorImoveis-*.deb
```

O `.deb` declara as dependências das bibliotecas Qt, permitindo que o sistema
as instale automaticamente. Depois da instalação, procure **Gestor de
Imóveis** no menu de aplicativos ou execute `GestorImoveis` no terminal.

### Windows

No computador Windows, instale **Qt 6 Desktop (MinGW ou MSVC)**, CMake e o
compilador correspondente. Abra o *Developer Command Prompt* do compilador,
ou um terminal em que `cmake` e Qt estejam disponíveis, e execute:

```bat
scripts\gerar-pacote-windows.bat
```

O arquivo `.zip` em `dist\windows` contém `GestorImoveis.exe`, as DLLs Qt e os
plugins necessários. Extraia todo o conteúdo do ZIP antes de abrir o `.exe`.
Não é necessário instalar Qt no computador que apenas executará o pacote.

### Pelo Qt Creator

Também é possível abrir `CMakeLists.txt`, selecionar um kit **Release** para
Linux ou Windows e usar o alvo `package`. O CMake Preset correspondente pode
ser escolhido como `linux-release` ou `windows-release`.

## Flatpak e atualizações no Linux

O ID oficial deste aplicativo é `br.com.Gadelha.GestorImoveis`. Ele identifica
o programa na loja, no menu e nas atualizações; não o altere após distribuir a
primeira versão.

Para testar o pacote Flatpak localmente, instale `flatpak` e `flatpak-builder`,
adicione o repositório Flathub e execute:

```bash
chmod +x scripts/testar-flatpak-local.sh
./scripts/testar-flatpak-local.sh
```

O script baixa o ambiente Qt/KDE usado na compilação, gera um repositório
local em `flatpak/repo`, instala o aplicativo e informa o comando para abri-lo.
Esse repositório é apenas para testes no mesmo computador. Para distribuir
atualizações a outras pessoas, publique o conteúdo de `flatpak/repo` em um
servidor HTTPS assinado, ou envie o manifesto para o Flathub.

## Primeiro acesso

No primeiro acesso, use as credenciais abaixo na tela de login:

| Campo | Valor |
|---|---|
| Usuário | `admin` |
| Senha | `1234` |

A tela inicial permite criar cadastros para outros usuários e alterar o usuário
e a senha do administrador. Para alterar o administrador, informe as
credenciais atuais; as novas credenciais ficam salvas no computador.

## Guia rápido de uso

1. Em **Imóveis**, clique em **Novo**, preencha ao menos título e diária e clique em **Salvar**. Endereço, capacidade, descrição e foto são opcionais.
2. Em **Clientes**, clique em **Novo**, informe nome e documento e salve. O documento identifica unicamente o hóspede.
3. Em **Reservas**, escolha o imóvel e o modo **Registrar novo aluguel**. Selecione hóspede, datas e plataforma; confira os valores e clique em **Registrar**.
4. O sistema bloqueia automaticamente períodos que coincidam com reservas já existentes no mesmo imóvel. Check-out e check-in no mesmo dia são permitidos.
5. Consulte a ocupação no calendário e o resultado financeiro em **Relatórios**.
6. Use **Exportar** na tela de reservas para gerar uma planilha CSV. Esse mesmo CSV pode ser importado em outro cadastro que já possua imóveis com os mesmos títulos. Para importar, clique em **Importar reservas** e escolha o arquivo.

## Formato de importação de reservas

Cada linha do arquivo representa uma reserva e deve conter os campos abaixo separados por ponto e vírgula (`;`):

```text
id_imovel;check_in;check_out;nome;documento;telefone;email;valor_bruto;plataforma
```

- Datas: `dd/mm/aaaa`.
- `plataforma` é opcional; se ausente, será usada **Airbnb**.
- Plataformas válidas: `Airbnb`, `Booking` e `Reserva Direta`.
- O imóvel precisa já existir. Linhas inválidas ou em conflito são mostradas no resultado da importação e não são gravadas.

Há um arquivo pronto para teste em `exemplos/novas_reservas_airbnb.txt`. Antes de importá-lo, cadastre um imóvel com ID 1.

Também é aceito o CSV de planilha gerado pelo próprio botão **Exportar**, inclusive com BOM UTF-8 e vírgula decimal. Nesse formato, o imóvel é associado pelo seu título; portanto, o imóvel correspondente deve existir antes da importação.

## Onde os dados são guardados

Os dados são salvos automaticamente na pasta de dados do aplicativo (`QStandardPaths::AppDataLocation`). Ela contém:

| Arquivo/pasta | Conteúdo |
|---|---|
| `imoveis.csv` | Dados principais dos imóveis. |
| `reservas.csv` | Reservas registradas. |
| `dados.json` | Campos complementares, hóspedes e próximo identificador. |
| `fotos/` | Cópias das fotos importadas. |

Para reiniciar o sistema do zero, feche o aplicativo e remova essa pasta de dados. Essa ação apaga as informações cadastradas; faça uma cópia antes se quiser preservá-las.

## Testes das classes de negócio

O teste das regras de negócio não depende do Qt. Na raiz do projeto:

```bash
g++ -std=c++17 -Wall -Wextra -Wpedantic -Iclasses testes/teste_classes.cpp -o teste_classes
./teste_classes
```

No Windows, execute `teste_classes.exe`. O teste cobre datas, conflitos, plataformas, persistência CSV, importação e relatórios.

## Estrutura do código-fonte

| Parte | Arquivos | Responsabilidade |
|---|---|---|
| Inicialização | `main.cpp` | Configura Qt, tema, login e janela principal. |
| Interface | `telalogin`, `mainwindow`, `pagina*` | Telas Qt e interação com o usuário. |
| Serviço/ponte | `sistema.h`, `sistema.cpp` | Conecta as telas às regras de negócio, converte tipos Qt/C++ e persiste dados extras. |
| Regras de negócio | `classes/*.hpp` | Entidades, conflitos, plataformas, importação, CSV e relatórios. |
| Componentes visuais | `rotuloimagem.h`, `calendarioreservas.h` | Foto redimensionável e calendário de ocupação. |
| Testes e exemplos | `testes/`, `exemplos/` | Verificação automatizada e arquivo de importação. |

As telas não acessam diretamente as classes da pasta `classes/`; todas usam a classe `Sistema`. Essa separação mantém a interface independente das regras de negócio.

## Regras de negócio importantes

- Duas reservas conflitam quando seus períodos se sobrepõem: `(inicioA < fimB) && (fimA > inicioB)`.
- A reserva deve ter check-out posterior ao check-in e valor bruto não negativo.
- A diária de um imóvel não pode ser negativa.
- Airbnb desconta 15% do valor bruto. No Booking, o valor bruto inclui R$ 80,00 de limpeza e o valor líquido é calculado sobre as diárias após 12% de comissão; a limpeza é apenas repassada. Reserva Direta não desconta comissão.
- Campos de texto gravados em CSV não podem conter `;` nem quebras de linha; esses caracteres são substituídos por espaço ao salvar.

## Limitações conhecidas

- Login demonstrativo com usuário e senha fixos; não há gerenciamento de contas.
- O modelo de reserva não contempla status, pagamento, quantidade de hóspedes ou observações.
- Alterar um hóspede não modifica a cópia dele mantida em reservas antigas.
- Importações de dados da versão antiga baseada somente em JSON não são suportadas; comece com a pasta de dados limpa.

## Documentação do código

Os arquivos C++ possuem comentários que descrevem responsabilidade de módulos, contratos públicos, regras de validação, persistência e decisões relevantes. A documentação foi mantida próxima ao código para facilitar a apresentação e manutenção do projeto.
