#pragma once

#include <QDate>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocale>
#include <QObject>
#include <QStandardPaths>
#include <QStringConverter>
#include <QTableWidget>
#include <QTextStream>
#include <algorithm>

// ---------- Modelos ----------
struct Imovel {
    int id = 0;
    QString nome, endereco, descricao, foto;
    double diaria = 0;
    int capacidade = 1;
};

struct Cliente {
    QString nome, documento, telefone, email; // o documento identifica o cliente
};

struct Reserva {
    int imovelId = 0;
    QString documento; // do cliente
    QDate entrada, saida;
    QString plataforma;
    double bruto = 0;
    int noites() const { return static_cast<int>(entrada.daysTo(saida)); }
};

// líquido = bruto - comissão - taxa fixa (nunca negativo)
struct Plataforma {
    QString nome;
    double comissao, taxaFixa;
};

struct Total {
    int reservas = 0;
    double bruto = 0, liquido = 0;
};

struct ResultadoImportacao {
    QStringList aceitas, conflitos, invalidas, novosImoveis;
    QString erro; // preenchido se o arquivo não pôde ser lido ou não tem o formato esperado
};

inline QString moeda(double v) { return QLocale(QLocale::Portuguese, QLocale::Brazil).toCurrencyString(v); }
inline QString dataBR(const QDate &d) { return d.toString("dd/MM/yyyy"); }

// ---------- Ajudantes de tabela (usados por todas as telas) ----------
// Preenche a tabela. "chaves" guarda um valor (ID, documento...) na 1ª célula de cada linha;
// a linha cuja chave for igual a "selecionar" fica selecionada.
inline void preencher(QTableWidget *t, const QList<QStringList> &linhas, const QVariantList &chaves = {},
                      const QVariant &selecionar = {})
{
    t->blockSignals(true);
    t->setRowCount(linhas.size());
    int escolhida = -1;
    for (int r = 0; r < linhas.size(); ++r) {
        for (int c = 0; c < linhas[r].size(); ++c) {
            const QString &texto = linhas[r][c];
            auto *item = new QTableWidgetItem(texto);
            if (texto.startsWith("R$"))
                item->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
            else if (texto.toInt() || texto == "0")
                item->setTextAlignment(Qt::AlignCenter);
            if (c == 0 && r < chaves.size())
                item->setData(Qt::UserRole, chaves[r]);
            t->setItem(r, c, item);
        }
        if (r < chaves.size() && chaves[r] == selecionar)
            escolhida = r;
    }
    escolhida >= 0 ? t->selectRow(escolhida) : t->clearSelection();
    t->blockSignals(false);
}

inline QVariant chaveSelecionada(QTableWidget *t)
{
    const auto itens = t->selectedItems();
    return itens.isEmpty() ? QVariant() : t->item(itens.first()->row(), 0)->data(Qt::UserRole);
}

// ---------- Dados do sistema ----------
// Guarda tudo em memória e em dados.json. Quem alterar as listas deve chamar salvar():
// ele grava o arquivo e emite "mudou", e todas as telas se atualizam.
class Dados : public QObject {
    Q_OBJECT
public:
    static Dados &instancia()
    {
        static Dados d;
        return d;
    }

    static QString pasta() // onde ficam dados.json e a pasta fotos/
    {
        const QString p = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        QDir().mkpath(p + "/fotos");
        return p;
    }

    QList<Imovel> imoveis;
    QList<Cliente> clientes;
    QList<Reserva> reservas;
    const QList<Plataforma> plataformas{{"Reserva Direta", 0, 0}, {"Airbnb", 0.15, 0}, {"Booking", 0.12, 80}};

    // ----- consultas -----
    Imovel *imovel(int id)
    {
        for (Imovel &i : imoveis)
            if (i.id == id) return &i;
        return nullptr;
    }

    Cliente *cliente(const QString &documento)
    {
        for (Cliente &c : clientes)
            if (c.documento == documento) return &c;
        return nullptr;
    }

    int novoId()
    {
        int maior = 0;
        for (const Imovel &i : imoveis) maior = qMax(maior, i.id);
        return maior + 1;
    }

    double liquido(const QString &plataforma, double bruto)
    {
        for (const Plataforma &p : plataformas)
            if (p.nome == plataforma) return qMax(0.0, bruto * (1 - p.comissao) - p.taxaFixa);
        return bruto;
    }
    double liquido(const Reserva &r) { return liquido(r.plataforma, r.bruto); }

    // Totais de um imóvel (id) e/ou de uma plataforma. Sem filtros = total geral.
    Total total(int imovelId = 0, const QString &plataforma = QString())
    {
        Total t;
        for (const Reserva &r : reservas) {
            if ((imovelId && r.imovelId != imovelId) || (!plataforma.isEmpty() && r.plataforma != plataforma))
                continue;
            ++t.reservas;
            t.bruto += r.bruto;
            t.liquido += liquido(r);
        }
        return t;
    }

    // Índices das reservas de um imóvel, em ordem de check-in
    QList<int> indices(int imovelId)
    {
        QList<int> lista;
        for (int i = 0; i < reservas.size(); ++i)
            if (reservas[i].imovelId == imovelId) lista << i;
        std::sort(lista.begin(), lista.end(), [this](int a, int b) { return reservas[a].entrada < reservas[b].entrada; });
        return lista;
    }

    // ----- reservas -----
    static bool datasValidas(const QDate &entrada, const QDate &saida)
    {
        return entrada.isValid() && saida.isValid() && entrada < saida;
    }

    // Conflito: (entradaA < saidaB) e (saidaA > entradaB). O dia do check-out de uma reserva
    // pode ser o check-in de outra.
    bool ocupado(int imovelId, const QDate &entrada, const QDate &saida)
    {
        for (const Reserva &r : reservas)
            if (r.imovelId == imovelId && entrada < r.saida && saida > r.entrada) return true;
        return false;
    }

    // Registra uma reserva. Devolve "" se deu certo ou a mensagem de erro.
    // "avisos" recebe a simulação de bloqueio das datas nas outras plataformas.
    QString registrar(int imovelId, const QString &documento, const QDate &entrada, const QDate &saida,
                      const QString &plataforma, QStringList *avisos = nullptr)
    {
        Imovel *im = imovel(imovelId);
        if (!im) return tr("Cadastre um imóvel antes de registrar um aluguel.");
        if (!cliente(documento)) return tr("Cadastre ou selecione um cliente primeiro.");
        if (!datasValidas(entrada, saida)) return tr("O check-out deve ser depois do check-in.");
        if (ocupado(imovelId, entrada, saida))
            return tr("Já existe uma reserva neste imóvel que entra em conflito com este período (overbooking).");
        reservas.append({imovelId, documento, entrada, saida, plataforma, entrada.daysTo(saida) * im->diaria});
        if (avisos)
            for (const Plataforma &p : plataformas)
                if (p.nome != plataforma)
                    *avisos << tr("[SINCRONIZAÇÃO] Reserva recebida via %1: bloqueando %2 a %3 no %4 (%5)")
                                   .arg(plataforma, dataBR(entrada), dataBR(saida), p.nome, im->nome);
        salvar();
        return {};
    }

    // Importa uma planilha no formato gerado por exportar() (botão "Exportar planilha"):
    //   Imóvel;Hóspede;Documento;Telefone;E-mail;Check-in;Check-out;Noites;Plataforma;Valor bruto;Valor líquido
    // - o imóvel é identificado pelo NOME; se não existir, é criado (diária estimada = valor bruto / noites);
    // - "Noites" e "Valor líquido" do arquivo são ignorados (o sistema recalcula) e a linha TOTAL também;
    // - aceita BOM, planilha salva em ANSI pelo Excel e valores como 1500,00 ou 1.500,00;
    // - reserva que já existe (mesmo imóvel, hóspede e datas) ou que sobrepõe outra vai para "conflitos".
    ResultadoImportacao importar(const QString &caminho)
    {
        ResultadoImportacao res;
        QFile f(caminho);
        if (!f.open(QIODevice::ReadOnly)) {
            res.erro = tr("Não foi possível abrir o arquivo.");
            return res;
        }
        const QByteArray bytes = f.readAll();
        QString texto = QString::fromUtf8(bytes);
        if (texto.contains(QChar::ReplacementCharacter)) texto = QString::fromLatin1(bytes); // Excel em ANSI
        if (texto.startsWith(QChar(0xFEFF))) texto.remove(0, 1);                              // marca BOM

        const QString formato = tr("O arquivo não está no formato esperado.\nUse uma planilha gerada pelo botão \"Exportar planilha\", "
                                   "com as colunas:\nImóvel;Hóspede;Documento;Telefone;E-mail;Check-in;Check-out;Noites;"
                                   "Plataforma;Valor bruto;Valor líquido");
        const QStringList linhas = texto.split('\n');
        bool cabecalhoLido = false;
        for (int n = 0; n < linhas.size(); ++n) {
            const QString linha = linhas[n].trimmed();
            if (linha.isEmpty()) continue;
            const QStringList c = linha.split(';');
            const QString nomeImovel = c[0].trimmed();

            if (!cabecalhoLido) { // a 1ª linha precisa ser o cabeçalho da planilha exportada
                const QString h = nomeImovel.toLower();
                if ((h != "imovel" && h != "imóvel") || c.size() < 11) {
                    res.erro = formato;
                    return res;
                }
                cabecalhoLido = true;
                continue;
            }
            if (nomeImovel.toUpper() == "TOTAL") continue;

            const QString nomeHospede = c.value(1).trimmed(), doc = c.value(2).trimmed();
            const QString resumo = tr("linha %1: %2 | %3 | %4 a %5")
                                       .arg(n + 1).arg(nomeImovel, nomeHospede, c.value(5).trimmed(), c.value(6).trimmed());
            const QDate entrada = QDate::fromString(c.value(5).trimmed(), "dd/MM/yyyy");
            const QDate saida = QDate::fromString(c.value(6).trimmed(), "dd/MM/yyyy");
            QString valor = c.value(9).trimmed();
            if (valor.contains(',')) valor.remove('.').replace(',', '.'); // 1.500,00 -> 1500.00
            bool okValor = false;
            const double bruto = valor.toDouble(&okValor);
            QString plataforma;
            for (const Plataforma &p : plataformas)
                if (p.nome.compare(c.value(8).trimmed(), Qt::CaseInsensitive) == 0) plataforma = p.nome;

            QString motivo;
            if (c.size() < 11) motivo = tr("campos faltando");
            else if (nomeImovel.isEmpty() || nomeHospede.isEmpty() || doc.isEmpty()) motivo = tr("imóvel, hóspede e documento são obrigatórios");
            else if (!datasValidas(entrada, saida)) motivo = tr("data inválida (use dd/mm/aaaa; check-out depois do check-in)");
            else if (plataforma.isEmpty()) motivo = tr("plataforma desconhecida: %1").arg(c[8].trimmed());
            else if (!okValor || bruto < 0) motivo = tr("valor inválido: %1").arg(c[9].trimmed());
            if (!motivo.isEmpty()) {
                res.invalidas << resumo + "  -> " + motivo;
                continue;
            }

            Imovel *im = nullptr;
            for (Imovel &i : imoveis)
                if (i.nome.compare(nomeImovel, Qt::CaseInsensitive) == 0) im = &i;
            if (im && ocupado(im->id, entrada, saida)) {
                const bool igual = std::any_of(reservas.begin(), reservas.end(), [&](const Reserva &r) {
                    return r.imovelId == im->id && r.documento == doc && r.entrada == entrada && r.saida == saida;
                });
                res.conflitos << resumo + (igual ? tr("  -> reserva já cadastrada") : tr("  -> CONFLITO DE DATAS (overbooking)"));
                continue;
            }
            if (!im) { // imóvel novo: a diária é estimada pelo valor da reserva
                imoveis.append({novoId(), nomeImovel, "", "", "", bruto / entrada.daysTo(saida), 1});
                im = &imoveis.last();
                res.novosImoveis << tr("%1 (ID %2, diária estimada %3)").arg(nomeImovel).arg(im->id).arg(moeda(im->diaria));
            }
            if (!cliente(doc)) clientes.append({nomeHospede, doc, c.value(3).trimmed(), c.value(4).trimmed()});
            reservas.append({im->id, doc, entrada, saida, plataforma, bruto});
            res.aceitas << resumo;
        }
        if (!cabecalhoLido) res.erro = formato; // arquivo vazio
        if (!res.aceitas.isEmpty()) salvar();
        return res;
    }

    // Exporta as reservas: ".txt" = uma linha por reserva; qualquer outro = planilha (.csv) que abre
    // no Excel (separador ";", vírgula decimal, linha de total).
    bool exportar(const QString &caminho)
    {
        QFile f(caminho);
        if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) return false;
        QTextStream s(&f);
        s.setEncoding(QStringConverter::Utf8);
        s.setGenerateByteOrderMark(true); // o Excel acerta os acentos
        const bool planilha = !caminho.endsWith(".txt", Qt::CaseInsensitive);
        auto br = [](double v) { return QString::number(v, 'f', 2).replace('.', ','); };
        auto lim = [](QString t) { return t.replace(';', ' ').replace('\n', ' '); };
        if (planilha)
            s << "Imóvel;Hóspede;Documento;Telefone;E-mail;Check-in;Check-out;Noites;Plataforma;Valor bruto;Valor líquido\n";
        int noites = 0;
        for (const Reserva &r : reservas) {
            const Imovel *im = imovel(r.imovelId);
            const Cliente *c = cliente(r.documento);
            const QString nomeImovel = im ? im->nome : "?", nomeCliente = c ? c->nome : r.documento;
            noites += r.noites();
            if (planilha)
                s << lim(nomeImovel) << ';' << lim(nomeCliente) << ';' << lim(r.documento) << ';' << lim(c ? c->telefone : "")
                  << ';' << lim(c ? c->email : "") << ';' << dataBR(r.entrada) << ';' << dataBR(r.saida) << ';' << r.noites()
                  << ';' << r.plataforma << ';' << br(r.bruto) << ';' << br(liquido(r)) << '\n';
            else
                s << QString("[%1] %2 | %3 a %4 | Hóspede: %5 | Doc: %6 | Bruto: %7 | Líquido: %8\n")
                         .arg(r.plataforma.toUpper(), nomeImovel, dataBR(r.entrada), dataBR(r.saida), nomeCliente,
                              r.documento, moeda(r.bruto), moeda(liquido(r)));
        }
        if (planilha) {
            const Total t = total();
            s << "TOTAL;;;;;;;" << noites << ";;" << br(t.bruto) << ';' << br(t.liquido) << '\n';
        }
        return true;
    }

    // ----- arquivo -----
    void salvar()
    {
        QJsonArray im, cl, rs;
        for (const Imovel &i : imoveis)
            im << QJsonObject{{"id", i.id}, {"nome", i.nome}, {"endereco", i.endereco}, {"descricao", i.descricao},
                              {"foto", i.foto}, {"diaria", i.diaria}, {"capacidade", i.capacidade}};
        for (const Cliente &c : clientes)
            cl << QJsonObject{{"nome", c.nome}, {"documento", c.documento}, {"telefone", c.telefone}, {"email", c.email}};
        for (const Reserva &r : reservas)
            rs << QJsonObject{{"imovel", r.imovelId}, {"cliente", r.documento}, {"entrada", r.entrada.toString(Qt::ISODate)},
                              {"saida", r.saida.toString(Qt::ISODate)}, {"plataforma", r.plataforma}, {"bruto", r.bruto}};
        QFile f(pasta() + "/dados.json");
        if (f.open(QIODevice::WriteOnly | QIODevice::Truncate))
            f.write(QJsonDocument(QJsonObject{{"imoveis", im}, {"clientes", cl}, {"reservas", rs}}).toJson());
        emit mudou();
    }

signals:
    void mudou(); // as telas escutam este sinal para se atualizar

private:
    Dados()
    {
        QFile f(pasta() + "/dados.json");
        if (!f.open(QIODevice::ReadOnly)) return;
        const QJsonObject raiz = QJsonDocument::fromJson(f.readAll()).object();
        for (const auto &v : raiz["imoveis"].toArray()) {
            const QJsonObject o = v.toObject();
            imoveis.append({o["id"].toInt(), o["nome"].toString(), o["endereco"].toString(), o["descricao"].toString(),
                            o["foto"].toString(), o["diaria"].toDouble(), o["capacidade"].toInt(1)});
        }
        for (const auto &v : raiz["clientes"].toArray()) {
            const QJsonObject o = v.toObject();
            clientes.append({o["nome"].toString(), o["documento"].toString(), o["telefone"].toString(), o["email"].toString()});
        }
        for (const auto &v : raiz["reservas"].toArray()) {
            const QJsonObject o = v.toObject();
            reservas.append({o["imovel"].toInt(), o["cliente"].toString(), QDate::fromString(o["entrada"].toString(), Qt::ISODate),
                             QDate::fromString(o["saida"].toString(), Qt::ISODate), o["plataforma"].toString(), o["bruto"].toDouble()});
        }
    }
};
