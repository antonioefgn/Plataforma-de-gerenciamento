// Implementação da autenticação e do cadastro antes do acesso ao sistema.
#include "telalogin.h"
#include "ui_telalogin.h"

#include <QCryptographicHash>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QMessageBox>
#include <QRegularExpression>
#include <QSettings>

namespace {
constexpr auto kUsuarioPadrao = "admin";
constexpr auto kSenhaPadrao = "1234";

bool usuarioValido(const QString &usuario)
{
    // Evita caracteres que podem interferir nas chaves do QSettings.
    static const QRegularExpression padrao("^[A-Za-z0-9_.-]{3,32}$");
    return padrao.match(usuario).hasMatch();
}

QString instrucaoUsuario()
{
    return QObject::tr("Use de 3 a 32 caracteres: letras, números, ponto, hífen ou _. ");
}
} // namespace

TelaLogin::TelaLogin(QWidget *parent) : QDialog(parent), ui(new Ui::TelaLogin)
{
    ui->setupUi(this);

    connect(ui->chkMostrarSenha, &QCheckBox::toggled, this, [this](bool on) {
        ui->editSenha->setEchoMode(on ? QLineEdit::Normal : QLineEdit::Password);
    });
    connect(ui->btnEntrar, &QPushButton::clicked, this, [this] { tentarLogin(); });
    connect(ui->btnCriarCadastro, &QPushButton::clicked, this, [this] { criarCadastro(); });
    connect(ui->btnAlterarAdmin, &QPushButton::clicked, this, [this] { alterarAdministrador(); });
    connect(ui->editUsuario, &QLineEdit::returnPressed, this, [this] { ui->editSenha->setFocus(); });
    connect(ui->editSenha, &QLineEdit::returnPressed, this, [this] { tentarLogin(); });
    ui->editUsuario->setFocus();
}

TelaLogin::~TelaLogin()
{
    delete ui;
}

void TelaLogin::tentarLogin()
{
    const QString usuario = ui->editUsuario->text().trimmed();
    const QString senha = ui->editSenha->text();
    QSettings ajustes;

    QString hashSalvo;
    if (usuario == usuarioAdministrador())
        hashSalvo = ajustes.value("administrador/senhaHash", hashSenha(kSenhaPadrao)).toString();
    else
        hashSalvo = ajustes.value("contas/" + usuario).toString();

    if (!hashSalvo.isEmpty() && senhaConfere(hashSalvo, senha)) {
        accept();
        return;
    }
    ui->erro->setText(tr("Usuário ou senha incorretos."));
    ui->editSenha->clear();
    ui->editSenha->setFocus();
}

QString TelaLogin::hashSenha(const QString &senha)
{
    return QString::fromLatin1(
        QCryptographicHash::hash(senha.toUtf8(), QCryptographicHash::Sha256).toHex());
}

bool TelaLogin::senhaConfere(const QString &hashSalvo, const QString &senha) const
{
    return hashSalvo == hashSenha(senha);
}

QString TelaLogin::usuarioAdministrador() const
{
    QSettings ajustes;
    return ajustes.value("administrador/usuario", QString::fromLatin1(kUsuarioPadrao)).toString();
}

bool TelaLogin::usuarioCadastrado(const QString &usuario) const
{
    QSettings ajustes;
    return ajustes.contains("contas/" + usuario);
}

void TelaLogin::criarCadastro()
{
    QDialog dialog(this);
    dialog.setWindowTitle(tr("Criar cadastro"));
    QFormLayout layout(&dialog);

    QLineEdit usuario;
    QLineEdit senha;
    QLineEdit confirmarSenha;
    senha.setEchoMode(QLineEdit::Password);
    confirmarSenha.setEchoMode(QLineEdit::Password);
    usuario.setPlaceholderText(tr("Ex.: maria.silva"));
    senha.setPlaceholderText(tr("No mínimo 4 caracteres"));
    confirmarSenha.setPlaceholderText(tr("Repita a senha"));

    layout.addRow(tr("Usuário:"), &usuario);
    layout.addRow(tr("Senha:"), &senha);
    layout.addRow(tr("Confirmar senha:"), &confirmarSenha);
    auto *botoes = new QDialogButtonBox(QDialogButtonBox::Cancel | QDialogButtonBox::Save, &dialog);
    botoes->button(QDialogButtonBox::Save)->setText(tr("Criar cadastro"));
    layout.addRow(botoes);
    connect(botoes, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    connect(botoes, &QDialogButtonBox::accepted, &dialog, [&] {
        const QString novoUsuario = usuario.text().trimmed();
        if (!usuarioValido(novoUsuario)) {
            QMessageBox::warning(&dialog, tr("Usuário inválido"), instrucaoUsuario());
            usuario.setFocus();
            return;
        }
        if (senha.text().size() < 4) {
            QMessageBox::warning(&dialog, tr("Senha inválida"),
                                 tr("A senha deve ter pelo menos 4 caracteres."));
            senha.setFocus();
            return;
        }
        if (senha.text() != confirmarSenha.text()) {
            QMessageBox::warning(&dialog, tr("Senhas diferentes"),
                                 tr("A confirmação deve ser igual à senha."));
            confirmarSenha.setFocus();
            return;
        }
        if (novoUsuario == usuarioAdministrador() || usuarioCadastrado(novoUsuario)) {
            QMessageBox::warning(&dialog, tr("Usuário já existe"),
                                 tr("Escolha outro nome de usuário."));
            usuario.setFocus();
            return;
        }
        QSettings ajustes;
        ajustes.setValue("contas/" + novoUsuario, hashSenha(senha.text()));
        dialog.accept();
    });

    if (dialog.exec() == QDialog::Accepted) {
        ui->editUsuario->setText(usuario.text().trimmed());
        ui->editSenha->clear();
        ui->erro->setText(tr("Cadastro criado. Informe sua senha para entrar."));
        ui->editSenha->setFocus();
    }
}

void TelaLogin::alterarAdministrador()
{
    QDialog dialog(this);
    dialog.setWindowTitle(tr("Alterar acesso do administrador"));
    QFormLayout layout(&dialog);

    QLineEdit usuarioAtual;
    QLineEdit senhaAtual;
    QLineEdit novoUsuario;
    QLineEdit novaSenha;
    QLineEdit confirmarSenha;
    senhaAtual.setEchoMode(QLineEdit::Password);
    novaSenha.setEchoMode(QLineEdit::Password);
    confirmarSenha.setEchoMode(QLineEdit::Password);
    usuarioAtual.setPlaceholderText(usuarioAdministrador());
    novoUsuario.setText(usuarioAdministrador());

    layout.addRow(tr("Usuário atual:"), &usuarioAtual);
    layout.addRow(tr("Senha atual:"), &senhaAtual);
    layout.addRow(tr("Novo usuário:"), &novoUsuario);
    layout.addRow(tr("Nova senha:"), &novaSenha);
    layout.addRow(tr("Confirmar senha:"), &confirmarSenha);
    auto *botoes = new QDialogButtonBox(QDialogButtonBox::Cancel | QDialogButtonBox::Save, &dialog);
    botoes->button(QDialogButtonBox::Save)->setText(tr("Salvar alterações"));
    layout.addRow(botoes);
    connect(botoes, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    connect(botoes, &QDialogButtonBox::accepted, &dialog, [&] {
        QSettings ajustes;
        const QString senhaAdmin = ajustes.value("administrador/senhaHash", hashSenha(kSenhaPadrao)).toString();
        const QString usuarioNovo = novoUsuario.text().trimmed();
        if (usuarioAtual.text().trimmed() != usuarioAdministrador() ||
            !senhaConfere(senhaAdmin, senhaAtual.text())) {
            QMessageBox::warning(&dialog, tr("Acesso negado"),
                                 tr("Informe as credenciais atuais do administrador."));
            senhaAtual.clear();
            senhaAtual.setFocus();
            return;
        }
        if (!usuarioValido(usuarioNovo)) {
            QMessageBox::warning(&dialog, tr("Usuário inválido"), instrucaoUsuario());
            novoUsuario.setFocus();
            return;
        }
        if (usuarioNovo != usuarioAdministrador() && usuarioCadastrado(usuarioNovo)) {
            QMessageBox::warning(&dialog, tr("Usuário já existe"),
                                 tr("Esse nome já pertence a um cadastro comum."));
            novoUsuario.setFocus();
            return;
        }
        if (novaSenha.text().size() < 4) {
            QMessageBox::warning(&dialog, tr("Senha inválida"),
                                 tr("A nova senha deve ter pelo menos 4 caracteres."));
            novaSenha.setFocus();
            return;
        }
        if (novaSenha.text() != confirmarSenha.text()) {
            QMessageBox::warning(&dialog, tr("Senhas diferentes"),
                                 tr("A confirmação deve ser igual à nova senha."));
            confirmarSenha.setFocus();
            return;
        }
        ajustes.setValue("administrador/usuario", usuarioNovo);
        ajustes.setValue("administrador/senhaHash", hashSenha(novaSenha.text()));
        dialog.accept();
    });

    dialog.exec();
}
