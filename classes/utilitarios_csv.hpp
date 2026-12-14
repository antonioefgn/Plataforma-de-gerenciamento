#ifndef UTILITARIOS_CSV_HPP
#define UTILITARIOS_CSV_HPP

// Funções pequenas usadas ao salvar ou abrir arquivos CSV.
// Elas ficaram em outro arquivo para que o GerenciadorCanais fique menor e
// trate apenas das regras de imóveis, reservas e plataformas.

#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace std;

// Troca ';' e quebras de linha por espaço, protegendo as colunas do CSV.
inline string limpar(const string& texto) {
    string resultado = texto;
    for (char& caractere : resultado)
        if (caractere == ';' || caractere == '\n' || caractere == '\r')
            caractere = ' ';
    return resultado;
}

// Remove espaços antes e depois do texto.
inline string aparar(const string& texto) {
    const size_t inicio = texto.find_first_not_of(" \t\r\n");
    if (inicio == string::npos)
        return "";
    const size_t fim = texto.find_last_not_of(" \t\r\n");
    return texto.substr(inicio, fim - inicio + 1);
}

// Remove o BOM do Excel, presente no início de alguns arquivos UTF-8.
inline string removerBom(string linha) {
    if (linha.size() >= 3 && static_cast<unsigned char>(linha[0]) == 0xEF
        && static_cast<unsigned char>(linha[1]) == 0xBB
        && static_cast<unsigned char>(linha[2]) == 0xBF)
        linha.erase(0, 3);
    return linha;
}

// Prepara uma linha e retorna true quando ela é vazia ou comentário.
inline bool ignorarLinha(string& linha) {
    linha = aparar(removerBom(linha));
    return linha.empty() || linha[0] == '#';
}

// Separa uma linha pelo ';', mantendo até o último campo vazio.
inline vector<string> dividir(const string& linha) {
    vector<string> campos;
    string campo;
    for (char caractere : linha) {
        if (caractere == ';') {
            campos.push_back(aparar(campo));
            campo.clear();
        } else {
            campo += caractere;
        }
    }
    campos.push_back(aparar(campo));
    return campos;
}

// Texto usado no CSV interno: ponto decimal e duas casas.
inline string numero(double valor) {
    ostringstream saida;
    saida << fixed << setprecision(2) << valor;
    return saida.str();
}

// Aceita tanto ponto quanto vírgula decimal.
inline double lerNumero(string texto) {
    for (char& caractere : texto)
        if (caractere == ',')
            caractere = '.';
    istringstream entrada(texto);
    double valor = 0.0;
    if (!(entrada >> valor))
        throw invalid_argument("Numero invalido: " + texto);
    return valor;
}

inline int lerInteiro(const string& texto) {
    try {
        return stoi(texto);
    } catch (const exception&) {
        throw invalid_argument("Numero inteiro invalido: " + texto);
    }
}

// Texto usado no Excel brasileiro: vírgula decimal.
inline string numeroExcel(double valor) {
    string texto = numero(valor);
    for (char& caractere : texto)
        if (caractere == '.')
            caractere = ',';
    return texto;
}

#endif
