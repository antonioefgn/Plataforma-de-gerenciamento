#ifndef IMOVEL_HPP
#define IMOVEL_HPP

#include <stdexcept>
#include <string>
#include <vector>
#include "reserva.hpp"

using namespace std;

// Agregado de reservas de um imóvel. É também o ponto central da prevenção de
// overbooking: toda inclusão compara a nova reserva às reservas já existentes.
class Imovel {
    int id;
    string titulo;
    double preco_diaria;
    vector<Reserva> reservas;

public:
    Imovel(int id, const string& titulo, double preco_diaria)
        : id(id), titulo(titulo), preco_diaria(preco_diaria) {
        // [PASSO 13] preco invalido
        if (preco_diaria < 0.0)
            throw invalid_argument("O preco da diaria nao pode ser negativo");
    }

    int get_id() const { return id; }
    const string& get_titulo() const { return titulo; }
    double get_preco_diaria() const { return preco_diaria; }
    const vector<Reserva>& get_reservas() const { return reservas; }

    // Insere uma reserva somente quando o período não se sobrepõe a outro.
    // Lança runtime_error em caso de conflito de datas.
    void adicionarReserva(const Reserva& nova) {
        // Um laço comum é mais fácil de acompanhar que algoritmos/lambdas aqui.
        for (const Reserva& reservaExistente : reservas) {
            if (reservaExistente.conflitaCom(nova))
                throw runtime_error("Conflito de datas no imovel " + to_string(id));
        }
        reservas.push_back(nova);
    }
};

#endif

