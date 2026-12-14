#pragma once

#include <QDialog>

namespace Ui { class TelaLogin; }

// Porta de entrada do programa. Mantém as credenciais em QSettings para que
// cadastros e alterações do administrador continuem válidos entre execuções.
class TelaLogin : public QDialog {
public:
    explicit TelaLogin(QWidget *parent = nullptr);
    ~TelaLogin() override;

private:
    void tentarLogin();
    void criarCadastro();
    void alterarAdministrador();
    QString usuarioAdministrador() const;
    bool senhaConfere(const QString &hashSalvo, const QString &senha) const;
    static QString hashSenha(const QString &senha);
    bool usuarioCadastrado(const QString &usuario) const;

    Ui::TelaLogin *ui;
};
