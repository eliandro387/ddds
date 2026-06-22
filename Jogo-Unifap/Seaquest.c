#include <stdio.h>       // Biblioteca para comandos de texto (printf)
#include <stdlib.h>      // Biblioteca para geração de posições aleatórias (rand)
#include <time.h>        // Biblioteca de tempo para alimentar o gerador aleatório
#include <windows.h>     // Biblioteca para ler teclas em tempo real e gerenciar a janela
#include <locale.h>      // Biblioteca necessária para ativar o suporte a caracteres Unicode

// --- CONFIGURAÇÃO DO TAMANHO DA TELA E VELOCIDADE PRINCIPAL ---
#define LARGURA 80       // Largura total da janela do jogo (80 colunas)
#define ALTURA 24        // Altura total da janela do jogo (24 linhas)
#define DELAY 45         // Jogo rápido e com controles precisos

// --- MATÉRIA: MATRIZES EM BLOCOS SÓLIDOS DE ALTA RESOLUÇÃO ---
#define SUB_ALTURA 3     // Altura do sprite do submarino
#define SUB_LARGURA 24   // Ajustado para 24 colunas para manter a proporção perfeita

// DIREÇÃO DIREITA: Cauda na esquerda, cabine e janela vazada no meio, bico na direita
const wchar_t *SUB_DIREITA[SUB_ALTURA] = { 
    L"    ▄███▄           ", 
    L"▄▄ ███ ███████████  ", 
    L"▀▀ ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀  " 
};

// DIREÇÃO ESQUERDA: Bico na esquerda, cabine e janela vazada no meio, cauda na direita
const wchar_t *SUB_ESQUERDA[SUB_ALTURA] = { 
    L"           ▄███▄    ", 
    L"  ███████████ ███ ▄▄", 
    L"  ▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀ ▀▀" 
};

#define INIMIGO_ALTURA 3 
#define INIMIGO_LARGURA 8
const wchar_t *INIMIGO_DIREITA[INIMIGO_ALTURA] = { L"⠀⠀▄▄⠀⠀", L"▄██████▄", L"▀▀⠀⠀▀▀" };
const wchar_t *INIMIGO_ESQUERDA[INIMIGO_ALTURA] = { L"⠀⠀▄▄⠀⠀", L"▄██████▄", L"▀▀⠀⠀▀▀" };

#define MERGULHADOR_ALTURA 3  
#define MERGULHADOR_LARGURA 7 
const wchar_t *MERG_DIREITA[MERGULHADOR_ALTURA] = { L"⠀▄▄▄▄ ", L"▀⠀⠀⠀▀", L"⠀⠀⠀" };
const wchar_t *MERG_ESQUERDA[MERGULHADOR_ALTURA] = { L" ▄▄▄▄⠀", L"▀⠀⠀⠀▀", L"⠀⠀⠀" };

// --- ESTRUTURAS DE CONTROLE (STRUCTS) ---
typedef struct { 
    int x, y;             
    int oxigenio, vidas;  
    int pontos, resgatados; 
    int direcao;          // Controla a orientação (1 = Direita, -1 = Esquerda)
} Submarino;

typedef struct { int x, y; int ativo; int dx; } Inimigo;
typedef struct { int x, y; int ativo; int dx; } Mergulhador;
typedef struct { int x, y; int ativo; int dx; } Torpedo;

// --- CONFIGURAÇÃO DOS OBJETOS ---
Submarino player;         
Inimigo tubaroes[3];      
Mergulhador refens[2];    
Torpedo tiro;             
int game_over = 0;        

// --- BUFFER DE VÍDEO DO WINDOWS ---
HANDLE hConsole;
CHAR_INFO consoleBuffer[LARGURA * ALTURA];
COORD bufferSize = {LARGURA, ALTURA};
COORD characterPos = {0, 0};
SMALL_RECT consoleWriteArea = {0, 0, LARGURA - 1, ALTURA - 1};

void configurar_tubarao(int i) {
    tubaroes[i].ativo = 1;                     
    tubaroes[i].y = 6 + (rand() % 12);         
    if (rand() % 2 == 0) {
        tubaroes[i].x = LARGURA;               
        tubaroes[i].dx = -1;                   
    } else {
        tubaroes[i].x = -INIMIGO_LARGURA;      
        tubaroes[i].dx = 1;                    
    }
}

void configurar_mergulhador(int i) {
    refens[i].ativo = 1;                       
    refens[i].y = 12 + (rand() % 6);           
    if (rand() % 2 == 0) {
        refens[i].x = LARGURA;                 
        refens[i].dx = -1;                     
    } else {
        refens[i].x = -MERGULHADOR_LARGURA;    
        refens[i].dx = 1;                      
    }
}

void inicializar_jogo() {
    player.x = 25; player.y = 10; 
    player.direcao = 1;                        // Começa olhando para a direita
    player.oxigenio = 100; player.vidas = 3; player.pontos = 0; player.resgatados = 0; 
    tiro.ativo = 0; game_over = 0;             

    for (int i = 0; i < 3; i++) configurar_tubarao(i);
    for (int i = 0; i < 2; i++) configurar_mergulhador(i);
}

void desenhar_tela() {
    // 1. Limpa o fundo do mar
    for (int y = 0; y < ALTURA; y++) {
        for (int x = 0; x < LARGURA; x++) {
            int indice = y * LARGURA + x; 
            if (y == 4) {
                consoleBuffer[indice].Char.UnicodeChar = L'▬'; 
                consoleBuffer[indice].Attributes = FOREGROUND_RED | FOREGROUND_INTENSITY;
            } else if (y < 4) {
                consoleBuffer[indice].Char.UnicodeChar = L' '; 
                consoleBuffer[indice].Attributes = FOREGROUND_BLUE | FOREGROUND_GREEN | FOREGROUND_RED;
            } else {
                consoleBuffer[indice].Char.UnicodeChar = L' '; 
                consoleBuffer[indice].Attributes = FOREGROUND_BLUE; 
            }
        }
    }

    // 2. DESENHO DO SUBMARINO: Imprime a nova matriz sólida com janelas e bico arredondado
    const wchar_t **spriteSub = (player.direcao == 1) ? SUB_DIREITA : SUB_ESQUERDA;
    
    for (int i = 0; i < SUB_ALTURA; i++) {
        for (int j = 0; j < SUB_LARGURA; j++) {
            int tX = player.x + j; int tY = player.y + i;
            if (tX >= 0 && tX < LARGURA && tY >= 0 && tY < ALTURA) {
                if (spriteSub[i][j] != L' ' && spriteSub[i][j] != L'⠀') { 
                    consoleBuffer[tY * LARGURA + tX].Char.UnicodeChar = spriteSub[i][j];
                    consoleBuffer[tY * LARGURA + tX].Attributes = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY; // Amarelo Dourado
                }
            }
        }
    }

    // 3. Desenho dos Tubarões
    for (int k = 0; k < 3; k++) {
        if (tubaroes[k].ativo) {
            const wchar_t **spriteTub = (tubaroes[k].dx == -1) ? INIMIGO_DIREITA : INIMIGO_ESQUERDA;
            for (int i = 0; i < INIMIGO_ALTURA; i++) {
                for (int j = 0; j < INIMIGO_LARGURA; j++) {
                    int tX = tubaroes[k].x + j; int tY = tubaroes[k].y + i;
                    if (tX >= 0 && tX < LARGURA && tY >= 0 && tY < ALTURA) {
                        if (spriteTub[i][j] != L' ' && spriteTub[i][j] != L'⠀') {
                            consoleBuffer[tY * LARGURA + tX].Char.UnicodeChar = spriteTub[i][j];
                            consoleBuffer[tY * LARGURA + tX].Attributes = FOREGROUND_GREEN | FOREGROUND_INTENSITY; 
                        }
                    }
                }
            }
        }
    }

    // 4. Desenho do Mergulhador
    for (int k = 0; k < 2; k++) {
        if (refens[k].ativo) {
            const wchar_t **spriteMerg = (refens[k].dx == 1) ? MERG_DIREITA : MERG_ESQUERDA;
            for (int i = 0; i < MERGULHADOR_ALTURA; i++) {
                for (int j = 0; j < MERGULHADOR_LARGURA; j++) {
                    int tX = refens[k].x + j; int tY = refens[k].y + i;
                    if (tX >= 0 && tX < LARGURA && tY >= 0 && tY < ALTURA) {
                        if (spriteMerg[i][j] != L' ' && spriteMerg[i][j] != L'⠀') {
                            consoleBuffer[tY * LARGURA + tX].Char.UnicodeChar = spriteMerg[i][j];
                            consoleBuffer[tY * LARGURA + tX].Attributes = FOREGROUND_BLUE | FOREGROUND_GREEN | FOREGROUND_INTENSITY; 
                        }
                    }
                }
            }
        }
    }

    // 5. Desenho do Torpedo
    if (tiro.ativo) {
        int indice = tiro.y * LARGURA + tiro.x;
        if (tiro.x >= 0 && tiro.x < LARGURA) {
            consoleBuffer[indice].Char.UnicodeChar = L'▬'; 
            consoleBuffer[indice].Attributes = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_INTENSITY; 
        }
    }

    WriteConsoleOutputW(hConsole, consoleBuffer, bufferSize, characterPos, &consoleWriteArea);

    SetConsoleCursorPosition(hConsole, (COORD){0, ALTURA});
    printf("SCORE: %05d | VIDAS: %d | OXIGENIO: %d%% | SALVOS: %d/6    \n", 
           player.pontos, player.vidas, player.oxigenio, player.resgatados);
}

void atualizar_jogo() {
    if (game_over) return; 

    if (player.y <= 4) {
        if (player.resgatados > 0 && player.oxigenio < 100) {
            player.pontos += player.resgatados * 200; 
            player.resgatados = 0;                    
        }
        if (player.oxigenio < 100) player.oxigenio += 5; 
    } else {
        if (rand() % 8 == 0) player.oxigenio--; 
    }

    if (player.oxigenio <= 0) { player.vidas--; player.oxigenio = 100; } 
    if (player.vidas <= 0) game_over = 1;                                

    for (int i = 0; i < 3; i++) {
        tubaroes[i].x += tubaroes[i].dx; 
        if ((tubaroes[i].dx == -1 && tubaroes[i].x < -INIMIGO_LARGURA) || 
            (tubaroes[i].dx == 1 && tubaroes[i].x > LARGURA)) {
            configurar_tubarao(i); 
        }
        if (player.y < tubaroes[i].y + INIMIGO_ALTURA && player.y + SUB_ALTURA > tubaroes[i].y) {
            if (player.x < tubaroes[i].x + INIMIGO_LARGURA && player.x + SUB_LARGURA > tubaroes[i].x) {
                player.vidas--;          
                configurar_tubarao(i);   
                if (player.vidas <= 0) game_over = 1;
            }
        }
    }

    for (int i = 0; i < 2; i++) {
        if (refens[i].ativo) {
            if (rand() % 2 == 0) refens[i].x += refens[i].dx; 
            if ((refens[i].dx == -1 && refens[i].x < -MERGULHADOR_LARGURA) || 
                (refens[i].dx == 1 && refens[i].x > LARGURA)) {
                configurar_mergulhador(i); 
            }
            if (player.y < refens[i].y + MERGULHADOR_ALTURA && player.y + SUB_ALTURA > refens[i].y) {
                if (player.x < refens[i].x + MERGULHADOR_LARGURA && player.x + SUB_LARGURA > refens[i].x) {
                    refens[i].ativo = 0;       
                    player.resgatados++;       
                    player.pontos += 50;       
                }
            }
        } else {
            if (rand() % 50 == 0) configurar_mergulhador(i); 
        }
    }

    if (tiro.ativo) {
        tiro.x += tiro.dx * 3; 
        if (tiro.x >= LARGURA || tiro.x < 0) tiro.ativo = 0;

        for (int i = 0; i < 3; i++) {
            if (tubaroes[i].ativo && tiro.y >= tubaroes[i].y && tiro.y < tubaroes[i].y + INIMIGO_ALTURA) {
                if (tiro.x >= tubaroes[i].x && tiro.x <= tubaroes[i].x + INIMIGO_LARGURA) {
                    tiro.ativo = 0;        
                    configurar_tubarao(i); 
                    player.pontos += 20;   
                }
            }
        }
    }
}

void ler_comandos() {
    if (game_over) {
        if (GetAsyncKeyState('R') & 0x8000) inicializar_jogo(); 
        return;
    }
    
    if ((GetAsyncKeyState(VK_UP) & 0x8000) && player.y > 2) player.y -= 1;
    if ((GetAsyncKeyState(VK_DOWN) & 0x8000) && player.y < ALTURA - SUB_ALTURA - 1) player.y += 1;
    
    if ((GetAsyncKeyState(VK_LEFT) & 0x8000) && player.x > 0) {
        player.x -= 2;       
        player.direcao = -1; 
    }
    
    if ((GetAsyncKeyState(VK_RIGHT) & 0x8000) && player.x < LARGURA - SUB_LARGURA) {
        player.x += 2;       
        player.direcao = 1;  
    }
    
    if ((GetAsyncKeyState(VK_SPACE) & 0x8000) && tiro.ativo == 0) {
        tiro.ativo = 1;      
        tiro.y = player.y + 1;    
        tiro.dx = player.direcao; 
        
        if (player.direcao == 1) {
            tiro.x = player.x + SUB_LARGURA; 
        } else {
            tiro.x = player.x - 1;           
        }
    }
}

int main() {
    setlocale(LC_ALL, "");                     
    srand(time(NULL));                         
    hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    system("mode con cols=80 lines=27");       
    
    inicializar_jogo();                        
    while (1) {                                
        ler_comandos();                        
        atualizar_jogo();                      
        desenhar_tela();                       
        Sleep(DELAY);                          
    }
    return 0;                                  
}