# Pano Fino: sistema de loja em C++

> 🚧 **Projeto em desenvolvimento, ainda não terminado.** Feito para estudo. Não use em uma loja de verdade.

Sistema de caixa e estoque para uma loja de roupas fictícia, escrito em **C++** e executado no terminal do Windows.

## O que já funciona

- Login com cinco níveis de acesso: administrador, supervisor, líder, caixa e operador
- Cadastro de produtos por categoria e consulta de estoque
- Venda com dinheiro, Pix, cartão ou crediário, com cálculo de troco
- Desconto liberado só com a senha de um superior
- Devolução de mercadoria, com retorno ao estoque
- Retirada de dinheiro do caixa (sangria) e registro de defeitos ou faltas
- Cadastro de clientes com pedido de consentimento (LGPD)
- Registro de movimentações para auditoria
- Backup e restauração do estoque

## O que falta

- **Nota fiscal:** a emissão é só uma simulação local, sem ligação com a SEFAZ e sem valor fiscal
- **Segurança:** as senhas e os dados de clientes ainda são gravados sem criptografia
- **Vendas:** cada venda aceita um produto por vez
- **Banco de dados:** os dados ficam em arquivos binários; a ideia é passar para um banco de dados

## Como testar

É preciso ter Windows e o compilador g++ (MinGW).

1. Baixe os arquivos deste repositório
2. Dê dois cliques em `compilar.bat`
3. No primeiro acesso, crie a senha do usuário `admin`

## O que pratiquei aqui

Structs, funções, leitura e gravação de arquivos binários, controle de acesso e regras de negócio de varejo.

## Autor

Carlos Eduardo Leiria Silva · [LinkedIn](https://www.linkedin.com/in/carlos-eduardo-leiria-silva-774a8324)
