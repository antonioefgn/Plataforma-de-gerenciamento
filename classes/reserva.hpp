#ifndef RESERVA_HPP
#define RESERVA_HPP

#include <stdexcept>
#include <string>
#include "data.hpp"
#include "hospede.hpp"

using namespace std;

// Reserva imutável após a criação. Guarda o intervalo [check-in, check-out),
// isto é, o dia de saída fica livre para o check-in de outra reserva.
class Reserva {
    private:
        Data check_in;
        Data check_out;
        Hospede hospede;
        float valor_bruto;
        string nome_plataforma;

    public:
        // Lança invalid_argument se o check-out nao for depois do check-in
        // ou se o valor bruto for negativo.
        Reserva(const Data& check_in, const Data& check_out, const Hospede& hospede, float valor_bruto, const string& nome_plataforma)
            : check_in(check_in), check_out(check_out), hospede(hospede),valor_bruto(valor_bruto), nome_plataforma(nome_plataforma) {
            if (!(check_in < check_out))
                throw invalid_argument("O check-out deve ser depois do check-in");
            if (valor_bruto < 0.0f)
                throw invalid_argument("O valor bruto nao pode ser negativo");
        }

    // Segue conforme o plano: (inicioA < fimB) && (fimA > inicioB).
    // Assim o check-out de uma reserva pode coincidir com o check-in de outra (troca no mesmo dia).
    bool conflitaCom(const Reserva& outra) const { // Verifica conflito 
        return (this->check_in < outra.check_out) && (this->check_out > outra.check_in);
    }

    // Getters retornam cópias para que o período de uma reserva já registrada
    // não possa ser alterado sem passar novamente pelas regras do imóvel.
    // Usar o const impede que os getters possam ser usados para alterar o valor das variaveis
    Data get_check_in() const { return check_in; }
    Data get_check_out() const { return check_out; }
    Hospede get_hospede() const { return hospede; }
    float get_valor_bruto() const { return valor_bruto; }
    string get_nome_plataforma() const { return nome_plataforma; }

    // Numero de noites da estadia
    int get_noites() const { return check_in.diasAte(check_out); }
};

#endif

