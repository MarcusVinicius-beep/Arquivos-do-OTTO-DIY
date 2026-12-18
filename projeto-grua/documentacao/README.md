# 🏗️ Robô Grua — Manual de Montagem

📄 Também disponível em PDF: [Manual_Robo_Grua.pdf](Manual_Robo_Grua.pdf)

Grua de torre impressa em 3D, controlada pelo celular via Wi-Fi. Um **ESP32** cria a própria rede Wi-Fi e hospeda uma página de controle com setas: duas giram a lança, duas sobem e descem o gancho. Tudo funciona **sem internet** e **sem instalar aplicativo**.

![Robô Grua — modelo 3D](imagens/robo-grua-preview.png)

> **Versão do projeto:** final de 09/12/2026 · **Desenvolvido por:** Equipe 4 — Maria Clara Brito Barreto, Marcus Vinicius Cerqueira Correa e Mariana Pirajá Martins Ferreira

---

## Sumário

1. [Como a grua funciona](#1-como-a-grua-funciona)
2. [Lista de materiais](#2-lista-de-materiais)
3. [Estrutura do repositório](#3-estrutura-do-repositório)
4. [Peças impressas em 3D](#4-peças-impressas-em-3d)
5. [Montagem mecânica](#5-montagem-mecânica)
6. [Montagem eletrônica](#6-montagem-eletrônica)
7. [Gravando o programa no ESP32](#7-gravando-o-programa-no-esp32)
8. [Usando a grua](#8-usando-a-grua)
9. [Ajustes e calibração](#9-ajustes-e-calibração)
10. [Solução de problemas](#10-solução-de-problemas)
11. [Segurança](#11-segurança)
12. [Créditos e licenças](#12-créditos-e-licenças)

---

## 1. Como a grua funciona

A grua tem **dois movimentos**, cada um com um servomotor de rotação contínua (MG90S):

| Movimento | Botões na página | Servo | Canal no PCA9685 |
|---|---|---|---|
| Giro da lança (cabeça giratória) | ← Esquerda / Direita → | Servo do giro | **0** |
| Subir e descer o gancho (carretel do guincho) | ↑ Subir / Descer ↓ | Servo do carretel | **1** |

**Regra de segurança do programa:** os servos só se movem **enquanto o botão está pressionado**. Ao soltar o botão — ou se o Wi-Fi cair — o sinal do servo é desligado em até 0,7 s e ele para.

```mermaid
flowchart LR
    C[📱 Celular] -- Wi-Fi Robô_grua --> E[ESP32]
    E -- I²C SDA 21 / SCL 22 --> P[PCA9685]
    P -- canal 0 --> S1[Servo do giro]
    P -- canal 1 --> S2[Servo do carretel]
    E -- GPIO 25 --> L[LED]
    E -- GPIO 26 --> B[Buzzer]
```

---

## 2. Lista de materiais

### Eletrônica (conforme o programa)

| Qtd. | Item | Observação |
|---|---|---|
| 1 | Placa **ESP32** (DevKit) | Cria a rede Wi-Fi e a página de controle |
| 1 | Módulo **PCA9685** (driver PWM de 16 canais, I²C) | Endereço padrão `0x40` (sem solda nos pads A0–A5) |
| 2 | Servomotor **MG90S de rotação contínua** | Giro e carretel |
| 1 | LED | Indica que o robô ligou (GPIO 25) |
| 1 | Resistor de **220 Ω** | Em série com o LED |
| 1 | Buzzer | Bipes de aviso (GPIO 26) |
| — | Jumpers / fios | |
| 1 | **Bateria 7,7 V, 13000 mAh** | Alimentação de todo o conjunto |
| 1 | Regulador de tensão (*step-down*) ajustado para 5 V | Obrigatório entre a bateria e o resto — ver [Alimentação](#alimentação) |

### Mecânica

| Qtd. | Item | Observação |
|---|---|---|
| — | Filamento (PLA) | Para as peças da estrutura |
| 1 | Gancho impresso em 3D | Arquivo em `impressao/Gancho_3D.3mf` (ver [créditos](#12-créditos-e-licenças)) |
| 1 | Fio de nylon, aprox. 1 metro | Linha do guincho |
| — | Cola | Para fixar o nó da linha no carretel |

### Software

- [Arduino IDE](https://www.arduino.cc/en/software) 2.x
- Pacote de placas **ESP32** (*esp32 by Espressif Systems*) no Gerenciador de Placas
- Biblioteca **Adafruit PWM Servo Driver Library** (Gerenciador de Bibliotecas)
- [Autodesk Fusion](https://www.autodesk.com/products/fusion-360) — só para abrir ou editar o modelo 3D
- Um fatiador (ex.: Bambu Studio, Cura, PrusaSlicer) — para imprimir

---

## 3. Estrutura do repositório

```
robo-grua/
├── README.md                          ← este manual
├── Manual_Robo_Grua.pdf               ← versão em PDF para imprimir
├── firmware/
│   └── sketchPCAatualizadoagoravai/
│       └── sketchPCAatualizadoagoravai.ino
├── cad/
│   └── ROBÔ_GRUA__VERSÃO_FINAL_09_12_2026_.f3d
├── impressao/
│   └── Gancho_3D.3mf
└── imagens/
    └── robo-grua-preview.png
```

> 💡 No Arduino IDE, o arquivo `.ino` **precisa estar dentro de uma pasta com o mesmo nome** dele (como acima), senão a IDE reclama.

---

## 4. Peças impressas em 3D

O modelo completo está em `cad/ROBÔ_GRUA__VERSÃO_FINAL_09_12_2026_.f3d` (Fusion). Os principais componentes do projeto são:

| Componente (nome no Fusion) | Função |
|---|---|
| **Torre_Fixa_Base** / **Torre** | Base em estrela (pés de apoio) e torre em treliça com 3 andares |
| **CRUZ** | Travessas diagonais da treliça da torre |
| **Eixo_de_Rotação_Base** / **Eixo_de_Rotação** | Eixo em que a parte de cima gira sobre a torre |
| **Cabeça_Giratória** | Plataforma que gira; recebe a lança e a contra-lança |
| **Cabine_do_servomotor** / **SERVO** | Alojamento do servomotor do giro |
| **Braço_Lança** | Lança em treliça, por onde passa a linha do gancho |
| **Roldana** | Roldanas que guiam a linha na ponta da lança |
| **Carretel_Guincho** | Carretel que enrola e desenrola a linha |
| **Contra_Lança** | Lado oposto da lança, com a caixa de contrapeso na ponta |
| **Gancho** | Peça separada: `impressao/Gancho_3D.3mf` |

### Configuração de impressão

**Gancho** (valores gravados no próprio arquivo `.3mf`):

| Parâmetro | Valor |
|---|---|
| Impressora | Bambu Lab P1S, bico 0,4 mm |
| Material | PLA |
| Altura de camada | 0,16 mm (primeira camada 0,2 mm) |
| Paredes | 3 |
| Camadas de topo / base | 6 / 4 |
| Preenchimento | 25 %, padrão *gyroid* |
| Suportes | Sim — árvore (automático), ângulo 25° |
| Temperatura | Bico 220 °C · Mesa 55 °C |
| Aba (*brim*) | Automática |

**Demais peças da grua:** impressas em uma **Bambu Lab A1**.

> 💡 Para exportar as peças: no Fusion, clique com o botão direito no corpo → **Salvar como malha** (STL/3MF) → importe no fatiador.

---

## 5. Montagem mecânica

Monte **de baixo para cima**, conferindo em cada etapa se a peça encaixa sem forçar.

### Passo 1 — Base e torre
1. Apoie a **base em estrela** em uma superfície plana. Os pés abertos dão estabilidade — não os corte nem os dobre.
2. Monte os **andares da torre** em treliça, encaixando as travessas em **CRUZ** entre os montantes. Os três andares devem ficar alinhados e sem torção.
3. Verifique se a torre está **vertical** (use um esquadro). Uma torre torta faz a lança girar desnivelada.

### Passo 2 — Eixo de rotação
1. Fixe o **eixo de rotação da base** no topo da torre.
2. Encaixe o **eixo de rotação** da cabeça giratória e teste: ele precisa girar **livre, sem raspar**.

### Passo 3 — Servo do giro e cabeça giratória
1. Instale o **servomotor do giro** na **cabine do servomotor**.
2. Prenda a **cabeça giratória** ao eixo, de modo que o servo a faça girar.
3. Gire à mão, devagar, nos dois sentidos. Se travar, corrija agora — com a fiação pronta fica mais difícil.

### Passo 4 — Lança e contra-lança
1. Fixe o **braço da lança** (treliça longa) na cabeça giratória.
2. Fixe a **contra-lança** no lado oposto. A caixa aberta na ponta é a **caixa do contrapeso** e abriga a eletrônica; confira o equilíbrio da grua com tudo instalado.
3. Monte as **roldanas** na ponta da lança. Elas têm que girar livres, sem a linha prender nas bordas.

### Passo 5 — Guincho (carretel) e gancho
1. Instale o **servomotor do carretel** e encaixe o **carretel do guincho**.
2. Prenda uma ponta do **fio de nylon** (cerca de 1 metro) no carretel, com nó e uma gota de cola, e passe-o pelas **roldanas** até a ponta da lança.
3. Amarre o **gancho** na outra ponta do fio.
4. Deixe a linha **esticada, sem folga**, mas sem tensão forte.

### Passo 6 — Eletrônica
Siga a [próxima seção](#6-montagem-eletrônica). Toda a parte eletrônica (bateria, regulador, ESP32 e PCA9685) fica **dentro da caixa do contrapeso**, na ponta da contra-lança. O peso da bateria ajuda a equilibrar a grua.

---

## 6. Montagem eletrônica

### Ligações

**ESP32 → PCA9685 (comunicação I²C)**

| ESP32 | PCA9685 |
|---|---|
| GPIO **21** (SDA) | SDA |
| GPIO **22** (SCL) | SCL |
| 3V3 | VCC (lógica) |
| GND | GND |

**PCA9685 → servos**

| PCA9685 | Servo |
|---|---|
| Canal **0** | Servo do **giro** |
| Canal **1** | Servo do **carretel** |

Cada servo tem 3 fios: **sinal** (laranja/amarelo), **+5 V** (vermelho) e **GND** (marrom/preto). Ligue conforme a serigrafia do módulo.

**Indicadores**

| ESP32 | Componente |
|---|---|
| GPIO **25** | LED + resistor de 220 Ω → GND |
| GPIO **26** | Buzzer → GND |

### Alimentação

A grua usa uma **bateria de 7,7 V / 13000 mAh**. Atenção: esse valor é **maior** do que os servos MG90S e o terminal V+ do PCA9685 suportam (cerca de 4,8 a 6 V).

- **Nunca ligue a bateria direto** nos servos ou no PCA9685. Passe-a por um **regulador *step-down* ajustado para 5 V** (confira a saída com um multímetro **antes** de conectar o resto).
- A saída de 5 V alimenta: o terminal **V+ do PCA9685** (servos) e o pino **VIN/5V do ESP32**.
- **Una todos os GNDs** (bateria, regulador, PCA9685 e ESP32). Sem GND comum, os servos se comportam de forma errática.
- Use um regulador que aguente a corrente dos dois servos com folga (sugestão: 3 A).
- Instale uma **chave liga/desliga** no positivo da bateria para desligar a grua com segurança.

### Conferência antes de ligar
- [ ] Saída do regulador medida: **5 V** (e não 7,7 V)
- [ ] SDA e SCL **não** estão trocados
- [ ] Sinal, +5 V e GND de cada servo na ordem certa
- [ ] GND comum entre todos os módulos
- [ ] Nenhum fio solto ou encostando em outro

---

## 7. Gravando o programa no ESP32

1. Abra o **Arduino IDE** e instale o pacote **esp32 (Espressif Systems)** e a biblioteca **Adafruit PWM Servo Driver Library**.
2. Abra `firmware/sketchPCAatualizadoagoravai/sketchPCAatualizadoagoravai.ino`.
3. Confira no início do arquivo:
   ```cpp
   #define USAR_WOKWI 0      // 0 = hardware real (o ESP32 cria a rede Wi-Fi)
   ```
   Use **`1`** apenas para testar no simulador Wokwi.
4. Em **Ferramentas → Placa**, escolha sua placa ESP32 (ex.: *ESP32 Dev Module*) e a **porta** USB correta.
5. Clique em **Carregar** (→).
6. Abra o **Monitor Serial** a **115200 baud**. Você deve ver:
   ```
   Rede Wi-Fi criada pelo ESP32!
   Nome: Robô_grua
   Senha: 18122026
   IP do ESP32: http://192.168.4.1
   Servidor HTTP iniciado na porta 80
   ```
7. Ao terminar a inicialização, o **LED acende** e o **buzzer toca dois bipes**: o robô está pronto.

> 💡 Se aparecer erro em `tone()`/`noTone()`, atualize o pacote esp32 para a versão 3.x. Se o erro for em `pca.begin()`, atualize a biblioteca Adafruit PWM Servo Driver.

---

## 8. Usando a grua

1. Ligue a grua e espere os **dois bipes**.
2. No celular, abra as configurações de Wi-Fi e conecte-se à rede:

   | | |
   |---|---|
   | **Rede** | `Robô_grua` |
   | **Senha** | `18122026` |

3. Abra o navegador e acesse **http://192.168.4.1**
4. A página **Robô grua** abre. Quando aparecer 🟢 **"Conectado à grua"**, está tudo certo.
5. **Segure** um botão para mover e **solte** para parar:

   | Botão | Tecla (no computador) | O que faz |
   |---|---|---|
   | ↑ **Subir** | seta ↑ | Enrola a linha — o gancho sobe |
   | ↓ **Descer** | seta ↓ | Desenrola a linha — o gancho desce |
   | ← **Esquerda** | seta ← | Gira a lança para a esquerda |
   | → **Direita** | seta → | Gira a lança para a direita |

Dá para usar **giro e carretel ao mesmo tempo** (um botão de cada eixo).

> 📶 O celular pode avisar "sem internet nesta rede". É normal: **mantenha a conexão** mesmo assim.

---

## 9. Ajustes e calibração

Tudo fica no início do arquivo `.ino`:

| Constante | Padrão | Para que serve |
|---|---|---|
| `VELOCIDADE_WEB` | `45` | Velocidade dos movimentos. Valores maiores = mais rápido (máx. 90). Se a grua balança o gancho demais, diminua. |
| `TEMPO_WEB_MS` | `700` | Tempo (ms) sem receber comando até o servo parar sozinho. |
| `PARADO_GIRO` / `PARADO_CARRETEL` | `90` | Ponto neutro de cada servo. Faixa comum: 87 a 93. |
| `NOME_REDE` / `SENHA_REDE` | `Robô_grua` / `18122026` | Nome e senha do Wi-Fi. **Troque a senha** se for usar a grua em locais públicos. |

**Sentido invertido?** Se "Subir" desenrolar a linha, ou o giro for para o lado errado, inverta os sinais `+` e `-` na função `receberComando()`:
```cpp
if (dir == "left")  { webGiroComando = PARADO_GIRO - VELOCIDADE_WEB; ... }
if (dir == "right") { webGiroComando = PARADO_GIRO + VELOCIDADE_WEB; ... }
```
ou simplesmente troque a posição dos fios dos servos nos canais do PCA9685.

---

## 10. Solução de problemas

| Problema | Provável causa | O que fazer |
|---|---|---|
| Monitor Serial: `ERRO: PCA9685 nao encontrado` | I²C mal ligado ou módulo sem energia | Confira SDA (21), SCL (22), VCC e GND. O programa trava de propósito até resolver. |
| Rede `Robô_grua` não aparece | ESP32 não iniciou, ou `USAR_WOKWI` está em `1` | Confirme `USAR_WOKWI 0` e regrave. Veja o Monitor Serial. |
| Não consigo conectar na rede | Alguns celulares tratam mal o acento (`ô`) no nome | Troque `NOME_REDE` por `Robo_grua`, regrave e reconecte. |
| A página não abre | Celular conectado a outra rede, ou 4G sequestrando a conexão | Desligue os dados móveis e acesse `http://192.168.4.1` (com `http://`). |
| Página mostra 🔴 "Sem conexão com a grua" | Sinal fraco ou Wi-Fi caiu | Chegue mais perto e recarregue a página. |
| Servo não se move | Sem alimentação nos servos, ou canal errado | Confira a fonte de 5 V no V+ do PCA9685, o GND comum e o canal (0 e 1). |
| Servo se move sozinho / treme | Falta de GND comum ou fonte fraca | Una os GNDs; use uma fonte com mais corrente. |
| Servo gira devagar quando deveria parar | Ponto neutro desajustado | O programa já desliga o sinal ao parar; se persistir, ajuste `PARADO_*`. |
| Gancho sobe quando deveria descer | Sentido invertido | Veja [Ajustes](#9-ajustes-e-calibração). |
| Fio enrosca no carretel | Fio frouxo ou fora das roldanas | Reposicione o fio nas roldanas e deixe-o esticado. |

---

## 11. Segurança

- 🔌 **Desligue a alimentação** antes de mexer na fiação.
- ⚖️ Respeite o **limite de carga** da grua: ela foi feita para objetos leves. Cargas pesadas forçam os servos e podem tombar a torre.
- 🧍 Mantenha **mãos, cabelo e fios afastados** do carretel e da lança enquanto ela gira.
- 👶 O gancho pode balançar: mantenha crianças e pessoas a uma distância segura da área de giro.
- 🔋 Use e carregue a bateria conforme as instruções do fabricante e nunca a deixe em curto-circuito.
- 🔥 Servos que esquentam muito ou fazem barulho forte devem ser desligados imediatamente.

---

## 12. Créditos e licenças

- **Grua (modelo 3D, firmware e manual):** Equipe 4 — Maria Clara Brito Barreto, Marcus Vinicius Cerqueira Correa e Mariana Pirajá Martins Ferreira
- **Gancho** (`Gancho_3D.3mf`): modelo **"Spielzeug Kranhaken"**, de **lllStevolll**, originalmente publicado no MakerWorld sob a licença *Standard Digital File License*. **Não é de autoria da nossa equipe.** Para o uso original e termos de redistribuição, consulte a página do modelo no MakerWorld.
- **Bibliotecas:** [Adafruit PWM Servo Driver Library](https://github.com/adafruit/Adafruit-PWM-Servo-Driver-Library) (BSD) e o núcleo Arduino-ESP32 da Espressif.

**Licença deste repositório:** ⚠️ _Equipe: escolher uma licença (ex.: MIT para o código, CC BY 4.0 para o modelo 3D) e adicionar o arquivo `LICENSE`._
