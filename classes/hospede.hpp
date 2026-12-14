#ifndef HOSPEDE_HPP
#define HOSPEDE_HPP

#include <string>

using namespace std;

// Entidade de domínio que representa a pessoa que realiza uma reserva.
// O documento é a chave de identificação usada pela camada Sistema;
class Hospede {
private:
    string nome;
    string documento;
    string telefone;
    string email;

public:
    Hospede() = default;
    Hospede(const string& nome, const string& documento, const string& telefone, const string& email)
        : nome(nome), documento(documento), telefone(telefone), email(email) {}

    string get_nome() const { return nome; }
    string get_documento() const { return documento; }
    string get_telefone() const { return telefone; }
    string get_email() const { return email; }

    // Texto curto para mostrar o hóspede em mensagens e exportações.
    string resumo() const {
        return nome + " | Doc: " + documento;
    }
};

#endif

