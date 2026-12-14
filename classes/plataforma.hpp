#ifndef PLATAFORMA_HPP
#define PLATAFORMA_HPP

#include <string>
#include <sstream>
#include <iomanip>
#include "reserva.hpp"

using namespace std;

// Interface polimórfica de um canal de reservas. Cada implementação informa
// sua própria regra de comissão e o formato de sua exportação textual.
class Plataforma {
protected:
    string nome;
    double taxaComissao;

public:
    Plataforma(const string& nome, double taxaComissao)
        : nome(nome), taxaComissao(taxaComissao) {}

    virtual ~Plataforma() = default;

    string get_nome() const { return nome; }

    // Valor que o hóspede vê/paga. Por padrão é somente o valor das diárias.
    virtual double calcularValorBruto(double valorDiarias) const { return valorDiarias; }
    virtual double calcularValorLiquido(double valorBruto) const = 0;
    virtual string formatarExportacao(const Reserva& r) const = 0;
};

class Airbnb : public Plataforma {
public:
    Airbnb() : Plataforma("Airbnb", 0.15) {}

    double calcularValorLiquido(double valorBruto) const override {
        return valorBruto * (1.0 - taxaComissao);
    }

    string formatarExportacao(const Reserva& r) const override {
        ostringstream oss;
        oss << fixed << setprecision(2);
        oss << "[AIRBNB] Hospede: " << r.get_hospede().resumo()
            << " | Liquido: R$ " << calcularValorLiquido(r.get_valor_bruto());
        return oss.str();
    }
};

class Booking : public Plataforma {
private:
    double taxaLimpeza;

public:
    Booking(double taxaLimpeza = 80.0)
        : Plataforma("Booking", 0.12), taxaLimpeza(taxaLimpeza) {}

    // No Booking, a taxa de limpeza faz parte do total pago pelo hóspede.
    double calcularValorBruto(double valorDiarias) const override {
        return valorDiarias + taxaLimpeza;
    }

    double calcularValorLiquido(double valorBruto) const override {
        // A limpeza é um repasse: ela é retirada do total antes da comissão.
        // Assim, R$ 100 de diária + R$ 80 de limpeza = R$ 180 bruto e
        // R$ 88 líquido (100 menos 12% de comissão), não R$ 8.
        const double diarias = valorBruto - taxaLimpeza;
        return diarias > 0.0 ? diarias * (1.0 - taxaComissao) : 0.0;
    }

    string formatarExportacao(const Reserva& r) const override {
        ostringstream oss;
        oss << fixed << setprecision(2);
        oss << "[BOOKING] Hospede: " << r.get_hospede().resumo()
            << " | Taxa Limpeza: R$ " << taxaLimpeza
            << " | Liquido: R$ " << calcularValorLiquido(r.get_valor_bruto());
        return oss.str();
    }
};

class ReservaDireta : public Plataforma {
public:
    ReservaDireta() : Plataforma("Reserva Direta", 0.0) {}

    double calcularValorLiquido(double valorBruto) const override {
        return valorBruto;
    }

    string formatarExportacao(const Reserva& r) const override {
        ostringstream oss;
        oss << fixed << setprecision(2);
        oss << "[DIRETA] Hospede: " << r.get_hospede().resumo()
            << " | Liquido: R$ " << calcularValorLiquido(r.get_valor_bruto());
        return oss.str();
    }
};

#endif

