#ifndef GERENCIADOR_CANAIS_HPP
#define GERENCIADOR_CANAIS_HPP

// Esta é a classe que coordena o sistema. Ela não cria telas: apenas guarda
// imóveis e plataformas, registra reservas e lê/grava arquivos de texto.

#include <algorithm>  // any_of: identifica reservas já sincronizadas
#include <cmath>      // abs: compara valores monetários com tolerância
#include <fstream>    // ifstream e ofstream: arquivos
#include <memory>     // unique_ptr: cada plataforma é guardada com segurança
#include <sstream>    // stringstream: monta textos e lê números
#include <stdexcept>  // invalid_argument e runtime_error
#include <string>
#include <vector>

#include "imovel.hpp"
#include "plataforma.hpp"
#include "utilitarios_csv.hpp"

using namespace std;

// Valores financeiros usados pelos relatórios.
struct Faturamento {
    double bruto = 0.0;
    double liquido = 0.0;
    int reservas = 0;
};

// Resumo da importação. Uma linha entra em apenas uma das quatro listas.
struct ResultadoImportacao {
    vector<string> aceitas;
    vector<string> duplicadas;
    vector<string> conflitos;
    vector<string> invalidas;
    vector<Reserva> reservasAceitas;
};

class GerenciadorCanais {
private:
    vector<Imovel> imoveis;
    vector<unique_ptr<Plataforma>> plataformas;

    // Soma uma reserva em um relatório. Assim a mesma regra não se repete.
    void somarReserva(Faturamento& total, const Reserva& reserva) const {
        total.bruto += reserva.get_valor_bruto();
        total.liquido += valorLiquido(reserva);
        ++total.reservas;
    }

    double valorLiquido(const Reserva& reserva) const {
        const Plataforma* plataforma = buscarPlataforma(reserva.get_nome_plataforma());
        return plataforma ? plataforma->calcularValorLiquido(reserva.get_valor_bruto())
                          : reserva.get_valor_bruto();
    }

    // Lê o formato técnico: id;entrada;saida;hospede;documento;telefone;e-mail;bruto;plataforma
    Reserva lerReserva(const vector<string>& campos, int& idImovel,
                       const string& plataformaPadrao) const {
        if (campos.size() < 8)
            throw invalid_argument("Campos faltando na reserva");

        idImovel = lerInteiro(campos[0]);
        const string plataforma = campos.size() >= 9 && !campos[8].empty()
                                    ? campos[8] : plataformaPadrao;
        if (!buscarPlataforma(plataforma))
            throw invalid_argument("Plataforma desconhecida: " + plataforma);

        return Reserva(Data::de_texto(campos[1]), Data::de_texto(campos[2]),
                       Hospede(campos[3], campos[4], campos[5], campos[6]),
                       static_cast<float>(lerNumero(campos[7])), plataforma);
    }

    // Lê o formato da planilha exportada. Nele, a primeira coluna é o título.
    Reserva lerReservaDaPlanilha(const vector<string>& campos, int& idImovel) const {
        if (campos.size() < 11)
            throw invalid_argument("Campos faltando na planilha");

        idImovel = 0;
        for (const Imovel& imovel : imoveis) {
            if (imovel.get_titulo() == campos[0]) {
                idImovel = imovel.get_id();
                break;
            }
        }
        if (idImovel == 0)
            throw invalid_argument("Imovel inexistente com titulo: " + campos[0]);
        if (!buscarPlataforma(campos[8]))
            throw invalid_argument("Plataforma desconhecida: " + campos[8]);

        return Reserva(Data::de_texto(campos[5]), Data::de_texto(campos[6]),
                       Hospede(campos[1], campos[2], campos[3], campos[4]),
                       static_cast<float>(lerNumero(campos[9])), campos[8]);
    }

    static void escreverLinhaRelatorio(ostream& saida, const string& nome,
                                       const Faturamento& total) {
        saida << "  " << nome << " | Reservas: " << total.reservas
              << " | Bruto: R$ " << total.bruto
              << " | Liquido: R$ " << total.liquido << '\n';
    }

public:
    // ---------- Cadastro e busca ----------

    void adicionarImovel(const Imovel& imovel) {
        if (buscarImovel(imovel.get_id()))
            throw runtime_error("Ja existe imovel com id " + to_string(imovel.get_id()));
        imoveis.push_back(imovel);
    }

    void adicionarPlataforma(unique_ptr<Plataforma> plataforma) {
        if (!plataforma)
            throw invalid_argument("Plataforma nula");
        plataformas.push_back(move(plataforma));
    }

    Imovel* buscarImovel(int id) {
        for (Imovel& imovel : imoveis)
            if (imovel.get_id() == id)
                return &imovel;
        return nullptr;
    }

    const Imovel* buscarImovel(int id) const {
        for (const Imovel& imovel : imoveis)
            if (imovel.get_id() == id)
                return &imovel;
        return nullptr;
    }

    const Plataforma* buscarPlataforma(const string& nome) const {
        for (const auto& plataforma : plataformas)
            if (plataforma->get_nome() == nome)
                return plataforma.get();
        return nullptr;
    }

    const vector<Imovel>& get_imoveis() const { return imoveis; }

    // ---------- Reservas ----------

    // Salva uma reserva e devolve mensagens simulando o bloqueio nos outros canais.
    vector<string> registrarReserva(int idImovel, const Reserva& reserva,
                                    const Plataforma* origem, ostream& saida) {
        if (!origem || !buscarPlataforma(origem->get_nome()))
            throw invalid_argument("Plataforma de origem invalida");
        if (reserva.get_nome_plataforma() != origem->get_nome())
            throw invalid_argument("A plataforma da reserva e diferente da origem");

        Imovel* imovel = buscarImovel(idImovel);
        if (!imovel)
            throw invalid_argument("Imovel inexistente: id " + to_string(idImovel));

        imovel->adicionarReserva(reserva); // Imovel verifica o conflito de datas.

        vector<string> avisos;
        for (const auto& plataforma : plataformas) {
            if (plataforma.get() == origem)
                continue;

            const string aviso = "[SINCRONIZACAO] Bloquear "
                + reserva.get_check_in().para_texto() + " a "
                + reserva.get_check_out().para_texto() + " em "
                + plataforma->get_nome() + " (imovel " + to_string(idImovel) + ")";
            avisos.push_back(aviso);
            saida << aviso << '\n';
        }
        return avisos;
    }

    // ---------- Relatórios ----------

    Faturamento faturamentoPorImovel(int idImovel) const {
        const Imovel* imovel = buscarImovel(idImovel);
        if (!imovel)
            throw invalid_argument("Imovel inexistente: id " + to_string(idImovel));

        Faturamento total;
        for (const Reserva& reserva : imovel->get_reservas())
            somarReserva(total, reserva);
        return total;
    }

    Faturamento faturamentoPorPlataforma(const string& nomePlataforma) const {
        if (!buscarPlataforma(nomePlataforma))
            throw invalid_argument("Plataforma inexistente: " + nomePlataforma);

        Faturamento total;
        for (const Imovel& imovel : imoveis)
            for (const Reserva& reserva : imovel.get_reservas())
                if (reserva.get_nome_plataforma() == nomePlataforma)
                    somarReserva(total, reserva);
        return total;
    }

    Faturamento faturamentoTotal() const {
        Faturamento total;
        for (const Imovel& imovel : imoveis)
            for (const Reserva& reserva : imovel.get_reservas())
                somarReserva(total, reserva);
        return total;
    }

    string relatorioFinanceiro() const {
        ostringstream saida;
        saida << fixed << setprecision(2) << "===== RELATORIO FINANCEIRO =====\nPor imovel:\n";
        for (const Imovel& imovel : imoveis)
            escreverLinhaRelatorio(saida, "[" + to_string(imovel.get_id()) + "] " + imovel.get_titulo(),
                                   faturamentoPorImovel(imovel.get_id()));

        saida << "Por plataforma:\n";
        for (const auto& plataforma : plataformas)
            escreverLinhaRelatorio(saida, plataforma->get_nome(),
                                   faturamentoPorPlataforma(plataforma->get_nome()));

        saida << "TOTAL:\n";
        escreverLinhaRelatorio(saida, "Geral", faturamentoTotal());
        return saida.str();
    }

    // ---------- CSV interno: usado para salvar e recuperar o sistema ----------

    void salvarImoveisCsv(ostream& saida) const {
        saida << "id;titulo;preco_diaria\n";
        for (const Imovel& imovel : imoveis)
            saida << imovel.get_id() << ';' << limpar(imovel.get_titulo()) << ';'
                  << numero(imovel.get_preco_diaria()) << '\n';
    }

    void salvarReservasCsv(ostream& saida) const {
        saida << "id_imovel;check_in;check_out;nome;documento;telefone;email;valor_bruto;plataforma\n";
        for (const Imovel& imovel : imoveis) {
            for (const Reserva& reserva : imovel.get_reservas()) {
                const Hospede hospede = reserva.get_hospede();
                saida << imovel.get_id() << ';' << reserva.get_check_in() << ';'
                      << reserva.get_check_out() << ';' << limpar(hospede.get_nome()) << ';'
                      << limpar(hospede.get_documento()) << ';' << limpar(hospede.get_telefone()) << ';'
                      << limpar(hospede.get_email()) << ';' << numero(reserva.get_valor_bruto()) << ';'
                      << limpar(reserva.get_nome_plataforma()) << '\n';
            }
        }
    }

    // Cada linha ruim vira um aviso. Assim uma linha não estraga o arquivo inteiro.
    vector<string> carregarImoveisCsv(istream& entrada) {
        vector<string> avisos;
        string linha;
        int numeroLinha = 0;

        while (getline(entrada, linha)) {
            ++numeroLinha;
            if (ignorarLinha(linha) || linha == "id;titulo;preco_diaria")
                continue;
            try {
                const vector<string> campos = dividir(linha);
                if (campos.size() < 3)
                    throw invalid_argument("campos faltando");
                adicionarImovel(Imovel(lerInteiro(campos[0]), campos[1], lerNumero(campos[2])));
            } catch (const exception& erro) {
                avisos.push_back("imoveis.csv, linha " + to_string(numeroLinha) + ": " + erro.what());
            }
        }
        return avisos;
    }

    vector<string> carregarReservasCsv(istream& entrada) {
        vector<string> avisos;
        string linha;
        int numeroLinha = 0;

        while (getline(entrada, linha)) {
            ++numeroLinha;
            if (ignorarLinha(linha) || linha == "id_imovel;check_in;check_out;nome;documento;telefone;email;valor_bruto;plataforma")
                continue;
            try {
                const vector<string> campos = dividir(linha);
                int idImovel = 0;
                const Reserva reserva = lerReserva(campos, idImovel, "");
                Imovel* imovel = buscarImovel(idImovel);
                if (!imovel)
                    throw invalid_argument("Imovel inexistente: id " + to_string(idImovel));
                imovel->adicionarReserva(reserva);
            } catch (const exception& erro) {
                avisos.push_back("reservas.csv, linha " + to_string(numeroLinha) + ": " + erro.what());
            }
        }
        return avisos;
    }

    void salvarCsv(const string& arquivoImoveis, const string& arquivoReservas) const {
        ofstream imoveisCsv(arquivoImoveis);
        ofstream reservasCsv(arquivoReservas);
        if (!imoveisCsv || !reservasCsv)
            throw runtime_error("Nao foi possivel gravar os arquivos CSV");
        salvarImoveisCsv(imoveisCsv);
        salvarReservasCsv(reservasCsv);
    }

    vector<string> carregarCsv(const string& arquivoImoveis, const string& arquivoReservas) {
        ifstream imoveisCsv(arquivoImoveis);
        ifstream reservasCsv(arquivoReservas);
        if (!imoveisCsv || !reservasCsv)
            throw runtime_error("Nao foi possivel abrir os arquivos CSV");

        vector<string> avisos = carregarImoveisCsv(imoveisCsv);
        vector<string> avisosReservas = carregarReservasCsv(reservasCsv);
        avisos.insert(avisos.end(), avisosReservas.begin(), avisosReservas.end());
        return avisos;
    }

    // ---------- Importação: aceita arquivo externo e planilha exportada ----------

    ResultadoImportacao importarReservas(istream& entrada, const string& plataformaPadrao,
                                         ostream& saida) {
        if (!buscarPlataforma(plataformaPadrao))
            throw invalid_argument("Plataforma inexistente: " + plataformaPadrao);

        ResultadoImportacao resultado;
        string linha;
        int numeroLinha = 0;

        while (getline(entrada, linha)) {
            ++numeroLinha;
            if (ignorarLinha(linha))
                continue;

            const vector<string> campos = dividir(linha);
            // Cabeçalhos e a linha TOTAL pertencem à planilha, não são reservas.
            if (campos[0] == "id_imovel" || campos[0] == "Imovel" || campos[0] == "TOTAL")
                continue;

            const string resumo = "linha " + to_string(numeroLinha) + ": " + linha;
            try {
                int idImovel = 0;
                const Reserva reserva = campos.size() >= 11
                    ? lerReservaDaPlanilha(campos, idImovel)
                    : lerReserva(campos, idImovel, plataformaPadrao);

                const Imovel* imovel = buscarImovel(idImovel);
                const bool jaCadastrada = imovel && any_of(imovel->get_reservas().begin(),
                                                            imovel->get_reservas().end(),
                    [&](const Reserva& existente) {
                        return existente.get_check_in() == reserva.get_check_in()
                            && existente.get_check_out() == reserva.get_check_out()
                            && existente.get_hospede().get_documento() == reserva.get_hospede().get_documento()
                            && existente.get_nome_plataforma() == reserva.get_nome_plataforma()
                            && abs(existente.get_valor_bruto() - reserva.get_valor_bruto()) < 0.005f;
                    });
                if (jaCadastrada) {
                    resultado.duplicadas.push_back(resumo);
                    continue;
                }

                registrarReserva(idImovel, reserva, buscarPlataforma(reserva.get_nome_plataforma()), saida);
                resultado.aceitas.push_back(resumo);
                resultado.reservasAceitas.push_back(reserva);
            } catch (const runtime_error&) {
                resultado.conflitos.push_back(resumo + " -> CONFLITO DE DATAS");
            } catch (const exception& erro) {
                resultado.invalidas.push_back(resumo + " -> " + erro.what());
            }
        }
        return resultado;
    }

    ResultadoImportacao importarReservasDeArquivo(const string& arquivo,
                                                  const string& plataformaPadrao,
                                                  ostream& saida) {
        ifstream entrada(arquivo);
        if (!entrada)
            throw runtime_error("Nao foi possivel abrir o arquivo: " + arquivo);
        return importarReservas(entrada, plataformaPadrao, saida);
    }

    // ---------- Planilha para Excel ----------

    void exportarPlanilha(ostream& saida) const {
        saida << "\xEF\xBB\xBF"; // BOM: faz o Excel reconhecer os acentos.
        saida << "Imovel;Hospede;Documento;Telefone;E-mail;Check-in;Check-out;Noites;"
                 "Plataforma;Valor bruto;Valor liquido\n";

        Faturamento total;
        int noites = 0;
        for (const Imovel& imovel : imoveis) {
            for (const Reserva& reserva : imovel.get_reservas()) {
                const Hospede hospede = reserva.get_hospede();
                const double liquido = valorLiquido(reserva);
                saida << limpar(imovel.get_titulo()) << ';' << limpar(hospede.get_nome()) << ';'
                      << limpar(hospede.get_documento()) << ';' << limpar(hospede.get_telefone()) << ';'
                      << limpar(hospede.get_email()) << ';' << reserva.get_check_in() << ';'
                      << reserva.get_check_out() << ';' << reserva.get_noites() << ';'
                      << limpar(reserva.get_nome_plataforma()) << ';'
                      << numeroExcel(reserva.get_valor_bruto()) << ';' << numeroExcel(liquido) << '\n';
                total.bruto += reserva.get_valor_bruto();
                total.liquido += liquido;
                noites += reserva.get_noites();
            }
        }
        saida << "TOTAL;;;;;;;" << noites << ";;" << numeroExcel(total.bruto) << ';'
              << numeroExcel(total.liquido) << '\n';
    }

    void exportarPlanilhaParaArquivo(const string& arquivo) const {
        ofstream saida(arquivo, ios::binary);
        if (!saida)
            throw runtime_error("Nao foi possivel gravar o arquivo: " + arquivo);
        exportarPlanilha(saida);
    }
};

#endif
