#include <iostream>
#include <string>
#include <fstream>
#include <iomanip>
#include <conio.h>
#include <ctime>
#include <cstring> 
#include <windows.h> 

using namespace std;

// ==========================================================================================
// [DOCUMENTAÇÃO DE DIRETRIZES E PENDÊNCIAS TÉCNICAS (BACKLOG DE EVOLUÇÃO)]
// ==========================================================================================
/*
 * PENDÊNCIA TÉCNICA REGISTRADA: Integração com o Web Service da SEFAZ (Ambiente de Produção/Homologação)
 * * Status Atual: SIMULADO LOCALMENTE.
 */

// ==========================================================================================
// [1] ESTRUTURAS DE DADOS (MODELOS DE BANCO DE DADOS LOCAL)
// ==========================================================================================

struct Produto {
    int id;                 
    char nome[50];          
    char tamanho[15];       
    char cor[30];           
    float preco;            
    int estoque;            
    char nfRecebimento[20]; 
};

struct Cliente {
    char cpf[15];               
    char nomeCompleto[80];      
    char telefone[20];          
    char email[60];             
    bool consentimentoLGPD;     
};

struct Usuario {
    char login[30];     
    char senha[20];     
    char cargo[20];      // ADMIN, SUPERVISOR, LIDER, CAIXA, OPERADOR
};

// ==========================================================================================
// [2] VARIÁVEIS GLOBAIS E FUNÇÕES UTILITÁRIAS DE SISTEMA
// ==========================================================================================

Usuario usuarioLogado = {"", "", ""};

void imprimirBorda() { 
    cout << "==========================================================================================" << endl; 
}

void limparBuffer() {
    cin.clear();
    cin.ignore(10000, '\n');
}

void lerEntradaSegura(char* destino, int tamanhoMaximo) {
    char ch;
    int i = 0;
    while (i < (tamanhoMaximo - 1)) {
        ch = _getch();
        if (ch == 13) { 
            break;
        }
        else if (ch == 8) { 
            if (i > 0) {
                i--;
                cout << "\b \b"; 
            }
        }
        else if (ch == 0 || ch == -32) {
            _getch(); 
        }
        else if (ch >= 32 && ch <= 126) { 
            destino[i] = ch;
            i++;
            cout << ch; 
        }
    }
    destino[i] = '\0'; 
    cout << endl;
}

string obterNomeCategoria(int id) {
    int cat = id / 100;
    switch(cat) {
        case 1:  return "Masc. Adulto";       case 12: return "Meias Fem.";
        case 2:  return "Fem. Adulto";        case 13: return "Lingerie";
        case 3:  return "Jovem Masc.";        case 14: return "Cuecas";
        case 4:  return "Jovem Fem.";         case 15: return "Sungas";
        case 5:  return "Inf. Masc.";         case 16: return "Toucas";
        case 6:  return "Inf. Fem.";          case 17: return "Praia Fem.";
        case 7:  return "Bebe Masc. (0-12)";  case 18: return "Bijuterias";
        case 8:  return "Bebe Fem. (0-12)";   case 19: return "Perfumaria";
        case 9:  return "Calcados Masc.";     case 20: return "Cintos/Acessorios";
        case 10: return "Calcados Fem.";      case 21: return "Eletronicos";
        case 11: return "Meias Masc.";
        default: return "Outros";
    }
}

string simularChaveAcessoSEFAZ(int numeroNF) {
    string baseCnpj = "1234567800019965001";
    char numFormatado[10];
    sprintf(numFormatado, "%09d", numeroNF);
    return "352607" + baseCnpj + string(numFormatado) + "9876543210";
}

void registrarLogGlobal(int id, string nome, float valor, int qtd, string tipoMovimentacao, string detalheOpcional) {
    ofstream log("log_sistema_geral.txt", ios::app); 
    if (log) {
        log << "[LOG]: " << left << setw(20) << tipoMovimentacao 
            << " | ID Ref: " << setw(5) << id 
            << " | Item/Ref: " << setw(22) << nome 
            << " | Qtd: " << setw(4) << qtd 
            << " | Valor: R$ " << setw(8) << fixed << setprecision(2) << valor
            << " | Op: " << setw(10) << usuarioLogado.login
            << " | Detalhe: " << detalheOpcional << endl;
        log.close();
    }
}

int gerarProximoIdLivre(int base) {
    ifstream arquivo("estoque.dat", ios::binary);
    if (!arquivo) return base + 1; 
    
    Produto p;
    int maior = base;
    while (arquivo.read(reinterpret_cast<char*>(&p), sizeof(Produto))) {
        if (p.id > maior && p.id < (base + 100)) {
            maior = p.id;
        }
    }
    arquivo.close();
    return maior + 1; 
}

bool buscarClientePorCPF(string cpfBusca, Cliente &cRetorno) {
    ifstream arq("clientes.dat", ios::binary);
    if (!arq) return false;
    
    Cliente c;
    while (arq.read(reinterpret_cast<char*>(&c), sizeof(Cliente))) {
        if (string(c.cpf) == cpfBusca) {
            cRetorno = c; 
            arq.close();
            return true;
        }
    }
    arq.close();
    return false;
}

// Auxiliar para autenticar supervisor/líder temporariamente em uma operação
bool autenticarSuperior(string &nomeSuperior, bool permiteLider) {
    ifstream arq("usuarios.dat", ios::binary);
    if (!arq) return false;

    char logDigitado[30], senDigitada[20];
    cout << "\n[AUTORIZAÇÃO REQUERIDA] Login do Superior: ";
    lerEntradaSegura(logDigitado, 30);
    cout << "Senha do Superior: ";
    char ch; int i = 0;
    while (i < 19) { 
        ch = _getch();
        if (ch == 13) break;
        else if (ch == 8) { if (i > 0) { i--; cout << "\b \b"; } }
        else if (ch >= 32 && ch <= 126) { senDigitada[i] = ch; i++; cout << "*"; }
    }
    senDigitada[i] = '\0'; cout << endl;

    Usuario u;
    while (arq.read(reinterpret_cast<char*>(&u), sizeof(Usuario))) {
        if (strcmp(u.login, logDigitado) == 0 && strcmp(u.senha, senDigitada) == 0) {
            string cargoStr = u.cargo;
            if (cargoStr == "ADMIN" || cargoStr == "SUPERVISOR" || (permiteLider && cargoStr == "LIDER")) {
                nomeSuperior = u.login;
                arq.close();
                return true;
            }
        }
    }
    arq.close();
    return false;
}

// ==========================================================================================
// [3] CONTROLE FINANCEIRO, LOGÍSTICA REVERSA E APONTAMENTO DE INCIDENTES
// ==========================================================================================

void realizarSangriaCaixa() {
    if (string(usuarioLogado.cargo) != "ADMIN" && string(usuarioLogado.cargo) != "SUPERVISOR" && string(usuarioLogado.cargo) != "CAIXA") {
        cout << "[ACESSO NEGADO]: Permissão insuficiente." << endl;
        return;
    }
    imprimirBorda();
    cout << "||                            REGISTRO OPERACIONAL DE SANGRIA                           ||" << endl;
    imprimirBorda();
    cout << "Digite o valor a ser retirado do caixa: R$ ";
    char valorBuf[15]; lerEntradaSegura(valorBuf, 15);
    float valorSangria = atof(valorBuf);

    if (valorSangria <= 0) { cout << "[ERRO]: Valor inválido!\n"; return; }
    cout << "Justificativa/Motivo: ";
    char motivoBuf[80]; lerEntradaSegura(motivoBuf, 80);

    registrarLogGlobal(0, "RETIRADA DE CAIXA", valorSangria, 1, "SANGRIA DE CAIXA", motivoBuf);
    cout << "\n>>> Sangria de R$ " << fixed << setprecision(2) << valorSangria << " registrada com sucesso! <<<\n";
}

void apontarFaltaDefeito() {
    if (string(usuarioLogado.cargo) != "ADMIN" && string(usuarioLogado.cargo) != "SUPERVISOR" && string(usuarioLogado.cargo) != "LIDER") {
        cout << "[ACESSO NEGADO]: Função restrita à Liderança ou Supervisão." << endl;
        return;
    }
    imprimirBorda();
    cout << "||                     REGISTRO DE INCIDENTE: FALTA OU DEFEITO                          ||" << endl;
    imprimirBorda();
    cout << "ID do Produto: ";
    char idBuf[10]; lerEntradaSegura(idBuf, 10);
    int idBusca = atoi(idBuf);

    cout << "Tipo de Ocorrência (1 - Produto com Defeito | 2 - Falta Crítica no Estoque): ";
    char tipoBuf[5]; lerEntradaSegura(tipoBuf, 5);
    string tipoOcorrencia = (tipoBuf[0] == '2') ? "FALTA NO ESTOQUE" : "PRODUTO DEFEITUOSO";

    cout << "Detalhes / Observações adicionais: ";
    char obsBuf[100]; lerEntradaSegura(obsBuf, 100);

    registrarLogGlobal(idBusca, "OCORRENCIA LOJA", 0.0f, 1, tipoOcorrencia, obsBuf);
    cout << "\n>>> Ocorrência registrada com sucesso para auditoria gerencial! <<<\n";
}

void realizarDevolucaoProduto() {
    if (string(usuarioLogado.cargo) != "ADMIN" && string(usuarioLogado.cargo) != "SUPERVISOR" && string(usuarioLogado.cargo) != "CAIXA") {
        cout << "[ACESSO NEGADO]: Permissão insuficiente." << endl;
        return;
    }
    imprimirBorda();
    cout << "||                           MÓDULO DE DEVOLUÇÃO E TROCAS                               ||" << endl;
    imprimirBorda();
    cout << "Digite o ID do produto devolvido pelo cliente: ";
    char idBuf[10]; lerEntradaSegura(idBuf, 10);
    int idBusca = atoi(idBuf);

    ifstream arquivoLeitura("estoque.dat", ios::binary);
    if (!arquivoLeitura) { cout << "[ERRO]: Banco de estoque inacessível.\n"; return; }

    Produto p; bool achou = false;
    ofstream arquivoTemporario("temp.dat", ios::binary);

    while (arquivoLeitura.read(reinterpret_cast<char*>(&p), sizeof(Produto))) {
        if (p.id == idBusca && idBusca > 0) {
            achou = true;
            cout << "Produto: " << p.nome << " | Estoque Físico: " << p.estoque << endl;
            cout << "Quantidade a devolver: ";
            char qtdBuf[10]; lerEntradaSegura(qtdBuf, 10);
            int qtdDevolvida = atoi(qtdBuf);

            if (qtdDevolvida <= 0) {
                cout << "[ABORTADO]: Quantidade inválida.\n";
                arquivoTemporario.write(reinterpret_cast<char*>(&p), sizeof(Produto));
                continue;
            }
            p.estoque += qtdDevolvida;
            float totalEstornado = p.preco * qtdDevolvida;
            cout << "Motivo do retorno: "; char motivoBuf[60]; lerEntradaSegura(motivoBuf, 60);

            registrarLogGlobal(p.id, p.nome, totalEstornado, qtdDevolvida, "DEVOLUÇÃO MERCA.", motivoBuf);
            cout << "\n>>> Devolução concluída com estorno no estoque! <<<\n";
        }
        arquivoTemporario.write(reinterpret_cast<char*>(&p), sizeof(Produto));
    }
    arquivoLeitura.close(); arquivoTemporario.close();
    if (achou) { remove("estoque.dat"); rename("temp.dat", "estoque.dat"); }
    else { remove("temp.dat"); cout << "[ERRO]: Produto não localizado.\n"; }
}

void visualizarExtratoAuditoria() {
    if (string(usuarioLogado.cargo) != "ADMIN" && string(usuarioLogado.cargo) != "SUPERVISOR") {
        cout << "[ACESSO NEGADO]: Área restrita à gestão." << endl;
        return;
    }
    ifstream log("log_sistema_geral.txt");
    if (!log) { cout << "[AVISO]: Nenhum registro de movimentação foi gerado ainda.\n"; return; }
    imprimirBorda();
    cout << "||                         EXTRATO DE AUDITORIA E LIVRO CAIXA                           ||" << endl;
    imprimirBorda();
    string linha;
    while (getline(log, linha)) { cout << linha << endl; }
    log.close();
    imprimirBorda();
}

// ==========================================================================================
// [4] MÓDULO DE AUTENTICAÇÃO E CONTROLE DE ACESSO (SECURITY)
// ==========================================================================================

bool realizarLogin() {
    ifstream arq("usuarios.dat", ios::binary);
    if (!arq) {
        // Primeira execução: a senha do administrador é escolhida aqui, nunca fica no código.
        Usuario admPadrao = {"admin", "", "ADMIN"};
        cout << "[PRIMEIRO ACESSO] Usuário: admin" << endl;
        while (strlen(admPadrao.senha) < 6) {
            cout << "Crie a senha do administrador (6 a 19 caracteres): ";
            char tecla; int n = 0;
            while (n < 19) {
                tecla = _getch();
                if (tecla == 13) break;
                else if (tecla == 8) { if (n > 0) { n--; cout << "\b \b"; } }
                else if (tecla >= 32 && tecla <= 126) { admPadrao.senha[n] = tecla; n++; cout << "*"; }
            }
            admPadrao.senha[n] = '\0'; cout << endl;
        }
        ofstream criarArq("usuarios.dat", ios::binary);
        criarArq.write(reinterpret_cast<char*>(&admPadrao), sizeof(Usuario));
        criarArq.close();
        arq.open("usuarios.dat", ios::binary); 
    }
    char logDigitado[30], senDigitada[20];
    imprimirBorda();
    cout << "||                                   TELA DE LOGIN                                      ||" << endl;
    imprimirBorda();
    
    cout << "Usuário/Login: "; lerEntradaSegura(logDigitado, 30); 
    cout << "Senha: ";
    char ch; int i = 0;
    while (i < 19) { 
        ch = _getch();
        if (ch == 13) break;
        else if (ch == 8) { if (i > 0) { i--; cout << "\b \b"; } }
        else if (ch >= 32 && ch <= 126) { senDigitada[i] = ch; i++; cout << "*"; }
    }
    senDigitada[i] = '\0'; cout << endl;

    Usuario u;
    while (arq.read(reinterpret_cast<char*>(&u), sizeof(Usuario))) {
        if (strcmp(u.login, logDigitado) == 0 && strcmp(u.senha, senDigitada) == 0) {
            usuarioLogado = u; arq.close();
            cout << "\n>>> Autenticado! Operador ativo: " << u.login << " (" << u.cargo << "). <<<\n\n";
            return true;
        }
    }
    arq.close(); cout << "\n[ERRO CRÍTICO]: Credenciais incorretas!\n"; return false;
}

void cadastrarUsuario() {
    Usuario novo;
    cout << "Digite o login do novo colaborador: "; lerEntradaSegura(novo.login, 30);
    cout << "Digite a senha de acesso: ";
    char ch; int i = 0;
    while (i < 19) {
        ch = _getch(); if (ch == 13) break;
        else if (ch == 8) { if (i > 0) { i--; cout << "\b \b"; } }
        else if (ch >= 32 && ch <= 126) { novo.senha[i] = ch; i++; cout << "*"; }
    }
    novo.senha[i] = '\0'; cout << endl;
    
    int opcaoCargo;
    while (true) {
        cout << "Nível (1-ADMIN | 2-SUPERVISOR | 3-LIDER | 4-CAIXA | 5-OPERADOR): ";
        char entradaNum[5]; lerEntradaSegura(entradaNum, 5);
        if (strlen(entradaNum) == 1 && entradaNum[0] >= '1' && entradaNum[0] <= '5') {
            opcaoCargo = entradaNum[0] - '0'; break;
        }
        cout << "[AVISO]: Opção inválida!\n";
    }
    if (opcaoCargo == 1) strcpy(novo.cargo, "ADMIN");
    else if (opcaoCargo == 2) strcpy(novo.cargo, "SUPERVISOR");
    else if (opcaoCargo == 3) strcpy(novo.cargo, "LIDER");
    else if (opcaoCargo == 4) strcpy(novo.cargo, "CAIXA");
    else strcpy(novo.cargo, "OPERADOR");

    ofstream arq("usuarios.dat", ios::binary | ios::app);
    arq.write(reinterpret_cast<char*>(&novo), sizeof(Usuario)); arq.close();
    cout << ">>> Novo colaborador registrado com sucesso! <<<\n";
}

void listarColaboradores() {
    ifstream arq("usuarios.dat", ios::binary); if (!arq) return;
    imprimirBorda();
    cout << left << setw(30) << "LOGIN / USUÁRIO" << setw(20) << "PERMISSÃO / CARGO" << endl;
    imprimirBorda();
    Usuario u;
    while (arq.read(reinterpret_cast<char*>(&u), sizeof(Usuario))) {
        cout << left << setw(30) << u.login << setw(20) << u.cargo << endl;
    }
    arq.close();
}

// ==========================================================================================
// [5] MÓDULO DE CLIENTES (COMPLIANCE LGPD)
// ==========================================================================================

void cadastrarClienteLGPD() {
    Cliente c;
    imprimirBorda();
    cout << "||                     CADASTRO DE CLIENTE (CONFORME LGPD)                              ||" << endl;
    imprimirBorda();
    cout << "Digite o CPF do cliente (com pontos e traço): "; lerEntradaSegura(c.cpf, 15);

    Cliente temporario;
    if (buscarClientePorCPF(c.cpf, temporario)) { cout << "[AVISO]: CPF já registrado!\n"; return; }

    cout << "Nome Completo: "; lerEntradaSegura(c.nomeCompleto, 80);
    cout << "Número de Telefone: "; lerEntradaSegura(c.telefone, 20);
    cout << "E-mail: "; lerEntradaSegura(c.email, 60);

    cout << "\nAutoriza o armazenamento seguro destas informações? (S/N): ";
    char consentimento; cin >> consentimento; limparBuffer();

    if (consentimento == 'S' || consentimento == 's') {
        c.consentimentoLGPD = true;
        ofstream arq("clientes.dat", ios::binary | ios::app);
        arq.write(reinterpret_cast<char*>(&c), sizeof(Cliente)); arq.close();
        cout << "\n>>> Cadastro efetivado em conformidade com a privacidade! <<<\n";
    } else {
        cout << "\n[RETIDO]: Sem consentimento os dados foram descartados.\n";
    }
}

// ==========================================================================================
// [6] MÓDULO FRENTE DE CAIXA (EMISSÃO DE NOTA FISCAL SIMULADA INTEGRADA)
// ==========================================================================================

void imprimirCupom(Produto p, int qtd, float subtotal, float desconto, float total, float pago, float troco, Cliente c, bool possuiCliente, bool ehPresente, string modalidadePagamento, string supervisorDesc) {
    srand(time(0));
    int numeroNF = rand() % 900000 + 100000; 
    string chaveAcesso = simularChaveAcessoSEFAZ(numeroNF);

    cout << "\n\n";
    imprimirBorda();
    cout << "                         LOJA DE ROUPAS PANO FINO LTDA                            " << endl;
    cout << "                     CNPJ: 12.345.678/0001-99 | IE: 110.220.330.111               " << endl;
    cout << "                    Rua das Flores, 150 - Centro - São Paulo/SP                   " << endl;
    imprimirBorda();
    
    if (ehPresente) cout << "                           *** CUPOM PARA PRESENTE *** " << endl;
    else cout << "               DANFE NFC-e - DOCUMENTO AUXILIAR DA NOTA FISCAL CONSUMIDOR             " << endl;
    imprimirBorda();
    
    cout << " [SIMULAÇÃO SEFAZ] EMISSÃO DE HOMOLOGAÇÃO LOCAL - SEM VALOR FISCAL REAL" << endl;
    imprimirBorda();
    cout << "NF-e NÚMERO: #" << numeroNF << "        | SÉRIE: 001       | PGTO: " << modalidadePagamento << endl;
    cout << "OPERADOR DE CAIXA: " << usuarioLogado.login << endl;
    if (!supervisorDesc.empty()) cout << "DESC. AUTORIZADO POR: " << supervisorDesc << endl;
    
    if (possuiCliente) cout << "CLIENTE: " << c.nomeCompleto << " | CPF: " << c.cpf << endl;
    else cout << "CLIENTE: CONSUMIDOR NÃO IDENTIFICADO" << endl;
    imprimirBorda();

    cout << left << setw(10) << "CÓDIGO" << setw(25) << "PRODUTO" << setw(10) << "TAM" << setw(12) << "COR" << "QTD" << endl;
    cout << left << setw(10) << p.id << setw(25) << p.nome << setw(10) << p.tamanho << setw(12) << p.cor << qtd << endl;
    imprimirBorda();

    if (!ehPresente) {
        cout << right << setw(65) << "PREÇO UNITÁRIO: R$ " << fixed << setprecision(2) << p.preco << endl;
        cout << right << setw(65) << "SUBTOTAL: R$ " << fixed << setprecision(2) << subtotal << endl;
        if (desconto > 0) cout << right << setw(65) << "DESCONTO: R$ " << fixed << setprecision(2) << desconto << endl;
        cout << right << setw(65) << "VALOR TOTAL COMPRA: R$ " << fixed << setprecision(2) << total << endl;
        if (modalidadePagamento == "DINHEIRO") {
            cout << right << setw(65) << "VALOR RECEBIDO: R$ " << fixed << setprecision(2) << pago << endl;
            cout << right << setw(65) << "TROCO: R$ " << fixed << setprecision(2) << troco << endl;
        }
        imprimirBorda();
        
        cout << "CHAVE DE ACESSO NFC-e (CONSULTA VIA PORTAL SEFAZ ESTADUAL):\n";
        cout << " " << chaveAcesso.substr(0,4) << " " << chaveAcesso.substr(4,4) << " " << chaveAcesso.substr(8,4) << " " 
             << chaveAcesso.substr(12,4) << " " << chaveAcesso.substr(16,4) << " " << chaveAcesso.substr(20,4) << " " 
             << chaveAcesso.substr(24,4) << " " << chaveAcesso.substr(28,4) << " " << chaveAcesso.substr(32,4) << " " 
             << chaveAcesso.substr(36,4) << " " << chaveAcesso.substr(40,4) << endl;
        imprimirBorda();
    }

    if (modalidadePagamento == "CREDIARIO (CONTA FIADO)") {
        cout << " [!] REGISTRO: Compra lançada no CREDIÁRIO corporativo do cliente.\n";
        imprimirBorda();
    }

    cout << " * TROCAS EM ATÉ 7 DIAS MEDIANTE APRESENTAÇÃO DESTA NF COD: #" << numeroNF << endl;
    imprimirBorda();
    cout << "\n\n";

    string tagLog = "VENDA (" + modalidadePagamento + ")";
    string detalheLog = possuiCliente ? "CPF: " + string(c.cpf) + " Chave SEFAZ: " + chaveAcesso : "Consumidor Final";
    registrarLogGlobal(p.id, p.nome, total, qtd, tagLog, detalheLog);
}

void realizarVendaCaixa() {
    if (string(usuarioLogado.cargo) != "ADMIN" && string(usuarioLogado.cargo) != "SUPERVISOR" && string(usuarioLogado.cargo) != "CAIXA") {
        cout << "[ACESSO NEGADO]: Permissão insuficiente para operar PDV." << endl;
        return;
    }

    imprimirBorda();
    cout << "||                                    MÓDULO DE VENDAS                                  ||" << endl;
    imprimirBorda();
    cout << "Deseja identificar o CPF do Cliente? (S/N): ";
    char identificar; cin >> identificar; limparBuffer();

    Cliente clienteSelecionado; bool possuiCliente = false;

    if (identificar == 'S' || identificar == 's') {
        cout << "Digite o CPF do cliente: "; char cpfBuffer[15]; lerEntradaSegura(cpfBuffer, 15); 
        
        if (buscarClientePorCPF(cpfBuffer, clienteSelecionado)) {
            possuiCliente = true;
            cout << ">>> Cliente Localizado: " << clienteSelecionado.nomeCompleto << " <<<\n\n";
        } else {
            cout << "[!] CPF não encontrado. Cadastrar agora? (S/N): ";
            char cadAgora; cin >> cadAgora; limparBuffer();
            if (cadAgora == 'S' || cadAgora == 's') {
                cadastrarClienteLGPD(); possuiCliente = buscarClientePorCPF(cpfBuffer, clienteSelecionado); 
            }
        }
    }

    while (true) {
        int idBusca;
        cout << "Digite o ID do produto para venda (ou 'C' para cancelar): ";
        char idBuffer[10]; lerEntradaSegura(idBuffer, 10); 

        if (strcmp(idBuffer, "C") == 0 || strcmp(idBuffer, "c") == 0) {
            cout << "\n[Venda Cancelada]. Retornando ao menu...\n"; return;
        }
        idBusca = atoi(idBuffer); 

        ifstream arquivoLeitura("estoque.dat", ios::binary);
        if (!arquivoLeitura) { cout << "[ERRO]: Banco de dados inacessível.\n"; return; }

        Produto p; bool achou = false;
        ofstream arquivoTemporario("temp.dat", ios::binary); 

        while (arquivoLeitura.read(reinterpret_cast<char*>(&p), sizeof(Produto))) {
            if (p.id == idBusca && idBusca > 0) {
                achou = true;
                cout << "\nItem: " << p.nome << " | Preço: R$ " << p.preco << " | Estoque: " << p.estoque << endl;
                
                int qtdVenda;
                do {
                    cout << "Quantidade adquirida: "; char qtdBuffer[10]; lerEntradaSegura(qtdBuffer, 10);
                    qtdVenda = atoi(qtdBuffer);
                    if (qtdVenda > 0 && qtdVenda <= p.estoque) break;
                    cout << "[AVISO]: Quantidade indisponível ou inválida!\n";
                } while (true);

                p.estoque -= qtdVenda; 
                float subtotal = p.preco * qtdVenda;
                float desconto = 0;
                string supervisorDesc = "";

                // SOLICITAÇÃO DE DESCONTO
                cout << "Deseja aplicar desconto nesta venda? (S/N): ";
                char querDesc; cin >> querDesc; limparBuffer();
                if (querDesc == 'S' || querDesc == 's') {
                    // Lideres podem aprovar desconto na falta de supervisor, por isso passamos 'true' no parâmetro
                    if (autenticarSuperior(supervisorDesc, true)) {
                        cout << "Desconto autorizado por " << supervisorDesc << "! Digite o valor do desconto: R$ ";
                        char descBuf[15]; lerEntradaSegura(descBuf, 15);
                        desconto = atof(descBuf);
                        if (desconto < 0 || desconto >= subtotal) {
                            cout << "[AVISO]: Valor de desconto abusivo ou inválido. Desprezado.\n";
                            desconto = 0;
                        }
                    } else {
                        cout << "[REJEITADO]: Senha ou nível de superior não autorizado!\n";
                    }
                }

                float totalPagar = subtotal - desconto;
                cout << "\nTotal Líquido a Pagar: R$ " << fixed << setprecision(2) << totalPagar << endl;
                
                string modalidadeForma = "DINHEIRO";
                float valorPago = 0;
                float troco = 0;

                cout << "Pagamento (1-Dinheiro | 2-Pix | 3-Cartão Créd/Deb | 4-Crediário): ";
                char pgBuf[5]; lerEntradaSegura(pgBuf, 5);
                
                if (pgBuf[0] == '1') {
                    modalidadeForma = "DINHEIRO";
                    do {
                        cout << "Digite o valor entregue em Dinheiro: R$ ";
                        char pagoBuf[15]; lerEntradaSegura(pagoBuf, 15);
                        valorPago = atof(pagoBuf);
                        if (valorPago >= totalPagar) break;
                        cout << "[AVISO]: Valor insuficiente para quitar a venda!\n";
                    } while (true);
                    troco = valorPago - totalPagar;
                    cout << ">>> TROCO DO CLIENTE: R$ " << fixed << setprecision(2) << troco << " <<<\n";
                }
                else if (pgBuf[0] == '2') modalidadeForma = "PIX";
                else if (pgBuf[0] == '3') modalidadeForma = "CARTAO CRED/DEB";
                else if (pgBuf[0] == '4') {
                    if (!possuiCliente) {
                        cout << "[RESTRIÇÃO]: Crediário exige vinculação obrigatória de CPF. Alterado para PIX.\n";
                        modalidadeForma = "PIX";
                    } else modalidadeForma = "CREDIARIO (CONTA FIADO)";
                } 
                else modalidadeForma = "PIX";

                cout << "\nCupom para Presente? (S/N): "; char tipoCupom; cin >> tipoCupom; limparBuffer();
                bool ehPresente = (tipoCupom == 'S' || tipoCupom == 's');

                imprimirCupom(p, qtdVenda, subtotal, desconto, totalPagar, valorPago, troco, clienteSelecionado, possuiCliente, ehPresente, modalidadeForma, supervisorDesc);

                if (p.estoque > 0) arquivoTemporario.write(reinterpret_cast<char*>(&p), sizeof(Produto));
                else cout << "[!] Alerta: Estoque deste item foi zerado na loja.\n";
            } else arquivoTemporario.write(reinterpret_cast<char*>(&p), sizeof(Produto));
        }
        arquivoLeitura.close(); arquivoTemporario.close();

        if (achou) { remove("estoque.dat"); rename("temp.dat", "estoque.dat"); break; } 
        else { remove("temp.dat"); cout << "[ERRO]: Código inválido! Tente novamente.\n\n"; imprimirBorda(); }
    }
}

// ==========================================================================================
// [7] RELATÓRIOS E CONSULTAS DE INVENTÁRIO (VISÕES ASSIMÉTRICAS)
// ==========================================================================================

void verEstoqueOperador() {
    ifstream arquivo("estoque.dat", ios::binary); if (!arquivo) return;
    imprimirBorda();
    cout << left << setw(10) << "CÓDIGO" << setw(20) << "CATEGORIA" << setw(18) << "NOME" << setw(8) << "TAM" << setw(10) << "COR" 
         << setw(12) << "PREÇO" << "ESTOQUE" << endl;
    Produto p;
    while (arquivo.read(reinterpret_cast<char*>(&p), sizeof(Produto))) {
        cout << left << setw(10) << p.id << setw(20) << obterNomeCategoria(p.id) << setw(18) << p.nome << setw(8) << p.tamanho 
             << setw(10) << p.cor << "R$ " << setw(9) << fixed << setprecision(2) << p.preco << p.estoque << endl;
    }
    arquivo.close(); imprimirBorda();
}

void verEstoqueAdministrador() {
    ifstream arquivo("estoque.dat", ios::binary); if (!arquivo) return;
    imprimirBorda();
    cout << left << setw(10) << "CÓDIGO" << setw(20) << "CATEGORIA" << setw(18) << "NOME" << setw(7) << "TAM" << setw(10) << "COR" 
         << setw(12) << "PREÇO" << setw(9) << "ESTOQUE" << setw(12) << "ÚLT. NF REC." << "TOTAL" << endl;
    
    float valorTotalEstoque = 0; Produto p;
    while (arquivo.read(reinterpret_cast<char*>(&p), sizeof(Produto))) {
        float totalItem = p.preco * p.estoque; 
        cout << left << setw(10) << p.id << setw(20) << obterNomeCategoria(p.id) << setw(18) << p.nome << setw(7) << p.tamanho 
             << setw(10) << p.cor << "R$ " << setw(9) << fixed << setprecision(2) << p.preco << setw(9) << p.estoque 
             << setw(12) << p.nfRecebimento << "R$ " << totalItem << endl;
        valorTotalEstoque += totalItem;
    }
    arquivo.close(); imprimirBorda();
    cout << " [RESTRITO GESTÃO] Capital Imobilizado Pano Fino: R$ " << fixed << setprecision(2) << valorTotalEstoque << endl;
    imprimirBorda();
}

// ==========================================================================================
// [8] MENUS COMPLEMENTARES E SUB-SISTEMAS ADMINISTRATIVOS
// ==========================================================================================

int escolherCategoria() {
    imprimirBorda();
    cout << " 1 - Masc. Adulto       | 11 - Meias Masc." << endl;
    cout << " 2 - Fem. Adulto        | 12 - Meias Fem." << endl;
    cout << " 3 - Jovem Masc.        | 13 - Lingerie" << endl;
    cout << " 4 - Jovem Fem.         | 14 - Cuecas" << endl;
    cout << " 5 - Inf. Masc.         | 15 - Sungas" << endl;
    cout << " 6 - Inf. Fem.          | 16 - Toucas" << endl;
    cout << " 0 - CANCELAR OPERAÇÃO" << endl;
    imprimirBorda();
    int escolha;
    while (true) {
        cout << "Escolha o índice da categoria (0 a 16): ";
        char catBuffer[5]; lerEntradaSegura(catBuffer, 5); escolha = atoi(catBuffer);
        if (escolha >= 0 && escolha <= 16 && strlen(catBuffer) > 0) return escolha;
        cout << "Opção inválida! ";
    }
}

void menuManutencaoSistema() {
    int opManut;
    do {
        cout << "\n--- CORE MANUTENÇÃO E INFRAESTRUTURA ---\n";
        cout << "1 - Cadastrar Novo Colaborador\n2 - Listar Colaboradores\n3 - Backup de Estoque\n4 - Restaurar Backup\n0 - Voltar\nOpção: ";
        char entradaOp[5]; lerEntradaSegura(entradaOp, 5);
        opManut = (strlen(entradaOp) == 1 && entradaOp[0] >= '0' && entradaOp[0] <= '4') ? (entradaOp[0] - '0') : -1;

        if (opManut == 1) cadastrarUsuario(); 
        else if (opManut == 2) listarColaboradores();
        else if (opManut == 3) {
            ifstream o("estoque.dat", ios::binary); ofstream d("estoque_backup.dat", ios::binary);
            if (o && d) { d << o.rdbuf(); cout << ">>> Backup executado! <<<\n"; }
            if (o) o.close(); if (d) d.close();
        }
        else if (opManut == 4) {
            char conf; cout << "[ALERTA]: Confirmar Restore? (S/N): "; cin >> conf; limparBuffer();
            if (conf == 'S' || conf == 's') {
                ifstream o("estoque_backup.dat", ios::binary); ofstream d("estoque.dat", ios::binary | ios::trunc);
                if (o && d) { d << o.rdbuf(); cout << ">>> RESTORE CONCLUÍDO! <<<\n"; }
                if (o) o.close(); if (d) d.close();
            }
        }
    } while (opManut != 0);
}

void menuAdministrador() {
    if (string(usuarioLogado.cargo) != "ADMIN" && string(usuarioLogado.cargo) != "SUPERVISOR") {
        cout << "[ACESSO NEGADO]: Área gerencial restrita!" << endl; return;
    }
    int op;
    do {
        cout << "\n1-Cadastrar Produto | 2-Ver Estoque (ADM) | 3-Cadastrar Cliente | 4-Auditar Livro Caixa | 5-Manutencao | 0-Voltar: ";
        char entradaOp[5]; lerEntradaSegura(entradaOp, 5);
        op = (strlen(entradaOp) == 1 && entradaOp[0] >= '0' && entradaOp[0] <= '5') ? (entradaOp[0] - '0') : -1;

        if (op == 1) {
            int cat = escolherCategoria(); if (cat == 0) continue;
            Produto p; p.id = gerarProximoIdLivre(cat * 100);
            
            cout << "Número da NF de Recebimento/Entrada do Fornecedor: "; 
            lerEntradaSegura(p.nfRecebimento, 20);
            
            if (strlen(p.nfRecebimento) == 0) {
                cout << "[ERRO]: Informar a NF de recebimento é obrigatório para auditoria!" << endl; continue;
            }

            cout << "Nome da Peça: "; lerEntradaSegura(p.nome, 50);
            cout << "Tamanho: "; lerEntradaSegura(p.tamanho, 15);
            cout << "Cor/Estampa: "; lerEntradaSegura(p.cor, 30);
            cout << "Preço de Venda: R$ "; char prBuf[15]; lerEntradaSegura(prBuf, 15); p.preco = atof(prBuf);
            cout << "Estoque Inicial: "; char esBuf[15]; lerEntradaSegura(esBuf, 15); p.estoque = atoi(esBuf);
            
            ofstream arquivo("estoque.dat", ios::binary | ios::app);
            arquivo.write(reinterpret_cast<char*>(&p), sizeof(Produto)); arquivo.close();
            
            string detalheEntrada = "NF Entrada Fornecedor: " + string(p.nfRecebimento) + " - Loja Pano Fino";
            registrarLogGlobal(p.id, p.nome, (p.preco * p.estoque), p.estoque, "ENTRADA DE ESTOQUE", detalheEntrada);
            
            cout << ">>> Produto registrado no sistema sob o Código/ID " << p.id << " [NF: " << p.nfRecebimento << "] <<<\n";
        } 
        else if (op == 2) verEstoqueAdministrador(); 
        else if (op == 3) cadastrarClienteLGPD();
        else if (op == 4) visualizarExtratoAuditoria(); 
        else if (op == 5) {
            if (string(usuarioLogado.cargo) == "ADMIN") menuManutencaoSistema();
            else cout << "[ACESSO RESTRITO]: Apenas o ADMIN pode realizar configurações estruturais.\n";
        }
    } while (op != 0);
}

// ==========================================================================================
// [9] NÚCLEO PRINCIPAL DE EXECUÇÃO (MAIN)
// ==========================================================================================
int main() {
    SetConsoleOutputCP(65001); 
    SetConsoleCP(65001);

    while (true) {
        if (realizarLogin()) break;
        _getch(); system("CLS");
    }

    int op;
    do {
        imprimirBorda();
        cout << "|| SISTEMA PANO FINO v3.0 | OPERADOR: " << left << setw(15) << usuarioLogado.login << " PERMISSÃO: " << setw(10) << usuarioLogado.cargo << " ||" << endl;
        imprimirBorda();
        cout << "1 - Consultar Estoque Geral (Modo Leitura)" << endl;
        cout << "2 - Registrar Nova Venda (NFC-e Simulada Local)" << endl;
        cout << "3 - Registrar Devolução/Troca de Mercadoria" << endl; 
        cout << "4 - Realizar Sangria de Caixa (Retirada)" << endl;         
        cout << "5 - Apontar Incidentes (Falta/Defeito de Produto) [Líder/Superv.]" << endl;
        cout << "6 - Painel Administrativo Gerencial [Admin/Superv.]" << endl;
        cout << "7 - Fazer Logoff (Trocar Operador)" << endl;
        cout << "0 - Sair e Fechar o Terminal" << endl;
        imprimirBorda();
        cout << "Selecione a operação desejada: ";
        
        char entradaOp[5]; lerEntradaSegura(entradaOp, 5);
        op = (strlen(entradaOp) == 1 && entradaOp[0] >= '0' && entradaOp[0] <= '7') ? (entradaOp[0] - '0') : -1;
        
        switch(op) {
            case 1: verEstoqueOperador(); break; 
            case 2: realizarVendaCaixa(); break; 
            case 3: realizarDevolucaoProduto(); break; 
            case 4: realizarSangriaCaixa(); break;     
            case 5: apontarFaltaDefeito(); break;
            case 6: menuAdministrador(); break; 
            case 7: 
                system("CLS");
                while (true) { if (realizarLogin()) break; _getch(); system("CLS"); }
                break;
        }
    } while (op != 0);
    
    return 0; 
}