#include <stdio.h>       // Biblioteca padrão de entrada/saída (usada para o printf)
#include <stdlib.h>      // Biblioteca padrão (usada para gerar números aleatórios com rand)
#include <time.h>        // Biblioteca de tempo (usada para iniciar a semente do rand)
#include <windows.h>     // Biblioteca do Windows (usada para controlar o console e ler o teclado)
#include <locale.h>      // Biblioteca de localização (fundamental para o console aceitar caracteres Unicode/Braille)

// --- DEFINIÇÃO DOS TAMANHOS DA TELA E DO CLOCK DO JOGO ---
#define LARGURA 80       // Define que a tela do jogo terá 80 colunas de largura
#define ALTURA 24        // Define que a tela do jogo terá 24 linhas de altura
#define DELAY 50         // VELOCIDADE DO JOGO: Reduzido para 50ms para deixar todo o jogo mais rápido e fluido

// --- DIMENSÕES E MATRIZES DOS SPRITES DE BOLINHAS (UNIFICAÇÃO ESTÉTICA) ---
#define SUB_ALTURA 3     // Altura da matriz do submarino
#define SUB_LARGURA 11   // Largura da matriz do submarino

// ORIENTAÇÃO PARA A DIREITA: Hélice na esquerda '⢰' e bico na direita '⠫⣤'
const wchar_t *SUB_DIREITA[SUB_ALTURA] = { 
    L"⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⣀⣀⣀⣸⣟⣁⣀⣀⡀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀⠀",
    L"⣠⣴⣶⣾⣿⣿⣻⡟⣻⣿⢻⣿⡟⣛⢻⣿⡟⣛⣿⡿⣛⣛⢻⣿⣿⣶⣦⣄⡀⠀",
    L"⠉⠛⠻⠿⠿⠿⠷⣼⣿⣿⣼⣿⣧⣭⣼⣿⣧⣭⣿⣿⣬⡭⠾⠿⠿⠿⠛⠉⠀"
};

// ORIENTAÇÃO PARA A ESQUERDA: Bico na esquerda '⣤⠝' e hélice na direita '⡆' (Inversão milimétrica)
const wchar_t *SUB_ESQUERDA[SUB_ALTURA] = { 
    L"⠀⠀⠀⣤⣤⠀⠀⠀", 
    L"⣤⠝⠛⠛⠛⠛⠛⠛⠛⡆", 
    L"⠀⠀⠀⠉⠉⠀⠀⠀" 
};


#define INIMIGO_ALTURA 3 // Altura da matriz do tubarão
#define INIMIGO_LARGURA 8// Largura da matriz do tubarão
// Desenho do Tubarão nadando para a DIREITA (vindo da esquerda)
const wchar_t *INIMIGO_DIREITA[INIMIGO_ALTURA] = { L"⠀⠀⢀⣤⠀⠀", L"⢰⣶⣿⣿⣿⣶⡄", L"⠙⠁⠀⠀⠙⠉" };
// DIREÇÃO: Desenho do Tubarão nadando para a ESQUERDA (vindo da direita)
const wchar_t *INIMIGO_ESQUERDA[INIMIGO_ALTURA] = { L"⠀⠀⣤⡀⠀⠀", L"⢠⣶⣿⣿⣿⣶⡆", L"⠉⠋⠀⠀⠉⠋" };

#define MERGULHADOR_ALTURA 3  // Altura da matriz do mergulhador
#define MERGULHADOR_LARGURA 7 // Largura da matriz do mergulhador
// Desenho do Mergulhador nadando para a DIREITA
const wchar_t *MERG_DIREITA[MERGULHADOR_ALTURA] = { L"⠀⢀⣤⠤⡄ ", L"⠪⠁⠀⠀⠕⠂", L"⠀⠀⠀⠀⠀" };
// DIREÇÃO: Desenho do Mergulhador nadando para a ESQUERDA
const wchar_t *MERG_ESQUERDA[MERGULHADOR_ALTURA] = { L" ⢠⠤⣤⡀⠀", L"⠐⠕⠀⠀⠈⠪", L"⠀⠀⠀⠀⠀" };

// --- ESTRUTURAS DE DADOS (STRUCTS) DO JOGO ---
typedef struct { 
    int x, y;             // Posição horizontal (x) e vertical (y) do jogador
    int oxigenio, vidas;  // Status de oxigênio (0 a 100) e quantidade de vidas
    int pontos, resgatados; // Pontuação atual e quantos mergulhadores estão dentro dele no momento
    int direcao;          // DIREÇÃO: Guarda para onde o submarino olha (1 = Direita, -1 = Esquerda)
} Submarino;

typedef struct { 
    int x, y;             // Posição do tubarão na tela
    int ativo;            // Se está visível (1) ou se foi destruído (0)
    int dx;               // DIREÇÃO/VELOCIDADE: Define o lado do movimento (1 = Direita, -1 = Esquerda)
} Inimigo;

typedef struct { 
    int x, y;             // Posição do mergulhador na tela
    int ativo;            // Se está na tela (1) ou se já foi pego (0)
    int dx;               // DIREÇÃO/VELOCIDADE: Define para onde ele nada (1 = Direita, -1 = Esquerda)
} Mergulhador;

typedef struct { 
    int x, y;             // Posição atual do torpedo
    int ativo;            // Se o tiro está viajando na tela (1) ou livre para disparar (0)
    int dx;               // DIREÇÃO: Guarda se o torpedo vai para a direita (1) ou esquerda (-1)
} Torpedo;

// --- VARIÁVEIS GLOBAIS ---
Submarino player;         // Cria o objeto do jogador
Inimigo tubaroes[3];      // Cria um array com 3 tubarões na tela
Mergulhador refens[2];    // Cria um array com 2 mergulhadores na tela ao mesmo tempo
Torpedo tiro;             // Cria o torpedo do jogador
int game_over = 0;        // Controla se o jogo acabou (1) ou continua rodando (0)

// --- CONFIGURAÇÕES DE BUFFER DA API DO WINDOWS (DESENHO RÁPIDO) ---
HANDLE hConsole;
CHAR_INFO consoleBuffer[LARGURA * ALTURA];
COORD bufferSize = {LARGURA, ALTURA};
COORD characterPos = {0, 0};
SMALL_RECT consoleWriteArea = {0, 0, LARGURA - 1, ALTURA - 1};

// --- FUNÇÃO: CONFIGURAR E GERAR TUBARÕES DOS DOIS LADOS ---
void configurar_tubarao(int i) {
    tubaroes[i].ativo = 1;                     // Ativa o tubarão para aparecer na tela
    tubaroes[i].y = 6 + (rand() % 12);         // Escolhe uma linha de profundidade aleatória
    
    // SURGIMENTO DOS DOIS LADOS: Escolhe aleatoriamente se nasce na esquerda ou na direita
    if (rand() % 2 == 0) {
        tubaroes[i].x = LARGURA;               // Nasce na borda DIREITA extrema
        tubaroes[i].dx = -1;                   // DIREÇÃO: Define que ele vai andar para a ESQUERDA (-1)
    } else {
        tubaroes[i].x = -INIMIGO_LARGURA;      // Nasce escondido na borda ESQUERDA extrema
        tubaroes[i].dx = 1;                    // DIREÇÃO: Define que ele vai andar para a DIREITA (+1)
    }
}

// --- FUNÇÃO: CONFIGURAR E GERAR MERGULHADORES DOS DOIS LADOS ---
void configurar_mergulhador(int i) {
    refens[i].ativo = 1;                       // Ativa o mergulhador
    refens[i].y = 12 + (rand() % 6);           // Faz ele aparecer nas partes mais profundas do mar
    
    // SURGIMENTO DOS DOIS LADOS: Sorteia se o mergulhador surgirá pela esquerda ou direita
    if (rand() % 2 == 0) {
        refens[i].x = LARGURA;                 // Nasce na borda DIREITA
        refens[i].dx = -1;                     // DIREÇÃO: Anda para a esquerda
    } else {
        refens[i].x = -MERGULHADOR_LARGURA;    // Nasce na borda ESQUERDA
        refens[i].dx = 1;                      // DIREÇÃO: Anda para a direita
    }
}

// --- FUNÇÃO: INICIALIZAR VARIÁVEIS DO JOGO ---
void inicializar_jogo() {
    player.x = 35; player.y = 10; player.direcao = 1; // Posição centralizada inicial e olhando para a direita
    player.oxigenio = 100; player.vidas = 3; player.pontos = 0; player.resgatados = 0; // Reseta os atributos do jogador
    tiro.ativo = 0; game_over = 0;             // Desativa o torpedo e limpa o estado de Game Over

    // Loops para configurar o nascimento inicial de cada elemento do mar
    for (int i = 0; i < 3; i++) configurar_tubarao(i);
    for (int i = 0; i < 2; i++) configurar_mergulhador(i);
}

// --- FUNÇÃO: RENDERIZAÇÃO E DESENHO NA TELA ---
void desenhar_tela() {
    // 1. Limpar cenário e pintar o fundo (Mar Azul Escuro e Linha Vermelha)
    for (int y = 0; y < ALTURA; y++) {
        for (int x = 0; x < LARGURA; x++) {
            int indice = y * LARGURA + x; // Converte posição (X,Y) em índice do array linear do buffer
            if (y == 4) {
                consoleBuffer[indice].Char.UnicodeChar = L'▬'; // Linha horizontal vermelha (Pôr do Sol do Atari)
                consoleBuffer[indice].Attributes = FOREGROUND_RED | FOREGROUND_INTENSITY;
            } else if (y < 4) {
                consoleBuffer[indice].Char.UnicodeChar = L' '; // Espaço em branco no céu/placar
                consoleBuffer[indice].Attributes = FOREGROUND_BLUE | FOREGROUND_GREEN | FOREGROUND_RED;
            } else {
                consoleBuffer[indice].Char.UnicodeChar = L' '; // Mar azul escuro
                consoleBuffer[indice].Attributes = FOREGROUND_BLUE; 
            }
        }
    }

    // 2. DIREÇÃO: Escolhe a matriz do Submarino de acordo com a tecla que o usuário clicou
    const wchar_t **spriteSub = (player.direcao == 1) ? SUB_DIREITA : SUB_ESQUERDA;
    for (int i = 0; i < SUB_ALTURA; i++) {
        for (int j = 0; j < SUB_LARGURA; j++) {
            int tX = player.x + j; int tY = player.y + i;
            if (tX >= 0 && tX < LARGURA && tY >= 0 && tY < ALTURA) {
                if (spriteSub[i][j] != L' ') { // Ignora espaços vazios para criar transparência
                    consoleBuffer[tY * LARGURA + tX].Char.UnicodeChar = spriteSub[i][j];
                    consoleBuffer[tY * LARGURA + tX].Attributes = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY; // Amarelo
                }
            }
        }
    }

    // 3. DIREÇÃO: Desenha os Tubarões orientados corretamente baseado no seu vetor de movimento (dx)
    for (int k = 0; k < 3; k++) {
        if (tubaroes[k].ativo) {
            // Se dx for -1, ele olha para a esquerda. Se for 1, olha para a direita
            const wchar_t **spriteTub = (tubaroes[k].dx == -1) ? INIMIGO_DIREITA : INIMIGO_ESQUERDA;
            for (int i = 0; i < INIMIGO_ALTURA; i++) {
                for (int j = 0; j < INIMIGO_LARGURA; j++) {
                    int tX = tubaroes[k].x + j; int tY = tubaroes[k].y + i;
                    if (tX >= 0 && tX < LARGURA && tY >= 0 && tY < ALTURA) {
                        if (spriteTub[i][j] != L' ') {
                            consoleBuffer[tY * LARGURA + tX].Char.UnicodeChar = spriteTub[i][j];
                            consoleBuffer[tY * LARGURA + tX].Attributes = FOREGROUND_GREEN | FOREGROUND_INTENSITY; // Verde
                        }
                    }
                }
            }
        }
    }

    // 4. DIREÇÃO: Desenha os Mergulhadores orientados para o lado correto em que nadam
    for (int k = 0; k < 2; k++) {
        if (refens[k].ativo) {
            const wchar_t **spriteMerg = (refens[k].dx == 1) ? MERG_DIREITA : MERG_ESQUERDA;
            for (int i = 0; i < MERGULHADOR_ALTURA; i++) {
                for (int j = 0; j < MERGULHADOR_LARGURA; j++) {
                    int tX = refens[k].x + j; int tY = refens[k].y + i;
                    if (tX >= 0 && tX < LARGURA && tY >= 0 && tY < ALTURA) {
                        if (spriteMerg[i][j] != L' ') {
                            consoleBuffer[tY * LARGURA + tX].Char.UnicodeChar = spriteMerg[i][j];
                            consoleBuffer[tY * LARGURA + tX].Attributes = FOREGROUND_BLUE | FOREGROUND_GREEN | FOREGROUND_INTENSITY; // Ciano
                        }
                    }
                }
            }
        }
    }

    // 5. Desenhar Torpedo
    if (tiro.ativo) {
        int indice = tiro.y * LARGURA + tiro.x;
        if (tiro.x >= 0 && tiro.x < LARGURA) {
            consoleBuffer[indice].Char.UnicodeChar = L'⠶'; // Desenho do projétil do Atari
            consoleBuffer[indice].Attributes = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY; // Amarelo
        }
    }

    // Envia o bloco completo de memória para renderizar tudo de uma vez sem piscar a tela
    WriteConsoleOutputW(hConsole, consoleBuffer, bufferSize, characterPos, &consoleWriteArea);

    // Reposiciona o cursor e exibe o painel de texto clássico embaixo da tela
    SetConsoleCursorPosition(hConsole, (COORD){0, ALTURA});
    printf("SCORE: %05d | VIDAS: %d | OXIGENIO: %d%% | SALVOS: %d/6    \n", 
           player.pontos, player.vidas, player.oxigenio, player.resgatados);
}

// --- FUNÇÃO: ATUALIZAÇÃO DA LÓGICA DO JOGO ---
void atualizar_jogo() {
    if (game_over) return; // Se for fim de jogo, para de processar os movimentos

    // Lógica do Oxigênio e do Barco na Superfície (y <= 4)
    if (player.y <= 4) {
        if (player.resgatados > 0 && player.oxigenio < 100) {
            player.pontos += player.resgatados * 200; // Pontua ao descarregar mergulhadores
            player.resgatados = 0;                    // Zera o contador de resgatados a bordo
        }
        if (player.oxigenio < 100) player.oxigenio += 5; // Enche o tanque de oxigênio rapidamente
    } else {
        if (rand() % 8 == 0) player.oxigenio--; // Gasta oxigênio aos poucos enquanto submerso
    }

    if (player.oxigenio <= 0) { player.vidas--; player.oxigenio = 100; } // Perde vida se acabar o oxigênio
    if (player.vidas <= 0) game_over = 1;                                // Ativa game over se zerar vidas

    // SURGIMENTO DOS DOIS LADOS: Move os tubarões baseado no seu vetor dx próprio (+1 ou -1)
    for (int i = 0; i < 3; i++) {
        tubaroes[i].x += tubaroes[i].dx; // Aplica o movimento contínuo
        
        // Verifica se o tubarão saiu completamente pelos limites esquerdo ou direito da tela
        if ((tubaroes[i].dx == -1 && tubaroes[i].x < -INIMIGO_LARGURA) || 
            (tubaroes[i].dx == 1 && tubaroes[i].x > LARGURA)) {
            configurar_tubarao(i); // Faz renascer em uma nova posição sorteada de qualquer lado
        }

        // Teste de Colisão Caixa (AABB): Submarino bateu no Tubarão
        if (player.y < tubaroes[i].y + INIMIGO_ALTURA && player.y + SUB_ALTURA > tubaroes[i].y) {
            if (player.x < tubaroes[i].x + INIMIGO_LARGURA && player.x + SUB_LARGURA > tubaroes[i].x) {
                player.vidas--;          // Perde uma vida pelo impacto
                configurar_tubarao(i);   // Reseta o tubarão agressor para longe
                if (player.vidas <= 0) game_over = 1;
            }
        }
    }

    // SURGIMENTO DOS DOIS LADOS: Move e atualiza os mergulhadores baseado no seu vetor dx próprio
    for (int i = 0; i < 2; i++) {
        if (refens[i].ativo) {
            if (rand() % 2 == 0) refens[i].x += refens[i].dx; // Move de forma cadenciada

            // Verifica se o mergulhador saiu da tela sem ser salvo
            if ((refens[i].dx == -1 && refens[i].x < -MERGULHADOR_LARGURA) || 
                (refens[i].dx == 1 && refens[i].x > LARGURA)) {
                configurar_mergulhador(i); // Faz nascer outro mergulhador de qualquer lado
            }

            // Teste de Colisão Caixa (AABB): Submarino encostou no Mergulhador (Resgate)
            if (player.y < refens[i].y + MERGULHADOR_ALTURA && player.y + SUB_ALTURA > refens[i].y) {
                if (player.x < refens[i].x + MERGULHADOR_LARGURA && player.x + SUB_LARGURA > refens[i].x) {
                    refens[i].ativo = 0;       // Desativa ele da tela (entrou no submarino)
                    player.resgatados++;       // Adiciona na contagem de tripulantes salvos
                    player.pontos += 50;       // Pontuação imediata pelo resgate
                }
            }
        } else {
            if (rand() % 50 == 0) configurar_mergulhador(i); // Sorteia o tempo para nascer um novo mergulhador
        }
    }

    // VELOCIDADE DE DISPARO: Controla a movimentação do torpedo ativo
    if (tiro.ativo) {
        // Multiplica o movimento por 3 pixels a cada volta do loop (Deixou o tiro super veloz!)
        tiro.x += tiro.dx * 3; 
        
        // Desativa o torpedo se ele cruzar o limite da tela (seja na esquerda 0 ou direita LARGURA)
        if (tiro.x >= LARGURA || tiro.x < 0) tiro.ativo = 0;

        // Teste de Colisão: Torpedo acertou o Tubarão
        for (int i = 0; i < 3; i++) {
            if (tubaroes[i].ativo && tiro.y >= tubaroes[i].y && tiro.y < tubaroes[i].y + INIMIGO_ALTURA) {
                if (tiro.x >= tubaroes[i].x && tiro.x <= tubaroes[i].x + INIMIGO_LARGURA) {
                    tiro.ativo = 0;        // Torpedo explode e some
                    configurar_tubarao(i); // Faz o tubarão atingido sumir e renascer em outro canto
                    player.pontos += 20;   // Adiciona pontos por abater o perigo
                }
            }
        }
    }
}

// --- FUNÇÃO: ENTRADAS DE COMANDO (INPUT DO JOGADOR) ---
void ler_comandos() {
    if (game_over) {
        if (GetAsyncKeyState('R') & 0x8000) inicializar_jogo(); // Permite reiniciar o jogo apertando R
        return;
    }
    
    // Movimentos Verticais básicos (Sobe e Desce de 1 em 1 linha)
    if ((GetAsyncKeyState(VK_UP) & 0x8000) && player.y > 2) player.y -= 1;
    if ((GetAsyncKeyState(VK_DOWN) & 0x8000) && player.y < ALTURA - SUB_ALTURA - 1) player.y += 1;
    
    // VELOCIDADE E DIREÇÃO DA ESQUERDA:
    if ((GetAsyncKeyState(VK_LEFT) & 0x8000) && player.x > 0) {
        player.x -= 2;       // VELOCIDADE: Submarino agora avança 2 colunas por clique (Dobro da velocidade antiga)
        player.direcao = -1; // DIREÇÃO: Muda o estado interno para -1 (O desenho vira automaticamente para a ESQUERDA)
    }
    // VELOCIDADE E DIREÇÃO DA DIREITA:
    if ((GetAsyncKeyState(VK_RIGHT) & 0x8000) && player.x < LARGURA - SUB_LARGURA) {
        player.x += 2;       // VELOCIDADE: Avança 2 colunas por clique para a direita
        player.direcao = 1;  // DIREÇÃO: Muda o estado interno para 1 (O desenho vira automaticamente para a DIREITA)
    }
    
    // VELOCIDADE DE DISPARO (GATILHO DO TORPEDO)
    if ((GetAsyncKeyState(VK_SPACE) & 0x8000) && tiro.ativo == 0) {
        tiro.ativo = 1;      // Liga o torpedo na tela
        tiro.y = player.y + 1; // Alinha verticalmente com o centro do casco do submarino
        tiro.dx = player.direcao; // DIREÇÃO: O torpedo copia para onde o submarino está olhando (-1 ou 1)
        
        // Posiciona horizontalmente o torpedo exatamente na saída do bico correto do submarino
        if (player.direcao == 1) {
            tiro.x = player.x + SUB_LARGURA; // Sai pela frente (Direita)
        } else {
            tiro.x = player.x - 1;           // Sai por trás (Esquerda)
        }
    }
}

// --- FUNÇÃO PRINCIPAL ---
int main() {
    setlocale(LC_ALL, "");                     // Ativa a tabela de caracteres do sistema para reconhecer o padrão Wide/Braille
    srand(time(NULL));                         // Alimenta a semente de números aleatórios com base no horário do computador
    hConsole = GetStdHandle(STD_OUTPUT_HANDLE);// Captura o controle de saída de tela do console Windows
    system("mode con cols=80 lines=27");       // Força o terminal a fixar o tamanho exato necessário para o jogo
    
    inicializar_jogo();                        // Executa as configurações de início dos objetos
    while (1) {                                // Inicia o Loop Principal Infinito do Game
        ler_comandos();                        // 1. Processa o teclado do usuário
        atualizar_jogo();                      // 2. Calcula movimentos e colisões físicas
        desenhar_tela();                       // 3. Imprime os gráficos na tela
        Sleep(DELAY);                          // Interrompe o processamento pelo tempo definido no Clock (DELAY)
    }
    return 0;                                  // Retorno padrão do programa C
}