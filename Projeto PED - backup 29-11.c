/***********************************************/
/* PED - Estrutura de Dados e Programacao      */
/* objetivo: rota de fuga segura em incendio   */
/*           usando grafo ponderado            */
/* salas e saidas = vertices                   */
/* corredores     = arestas (peso = minutos)   */
/***********************************************/

#include <stdio.h>   // entrada e saida: printf, scanf, fopen, fscanf
#include <stdlib.h>  // malloc, free, system, abs
#include <string.h>  // strlen
#ifdef _WIN32
#include <windows.h> // Sleep (pausa no modo automatico)
#else
#include <unistd.h>  // usleep
#endif

#define INF 1000000  // significa "nunca": fogo nao chega / sem caminho
#define LARG 100     // largura do desenho (colunas do terminal)
#define ALT 22       // altura do desenho (linhas do terminal)


/***********************************************/
/* Definicao dos Registros e da Estrutura      */
/***********************************************/
struct NODO{
  int vertice;            // sala onde este corredor termina
  int tempo;              // minutos para atravessar o corredor (peso)
  struct NODO *prox;      // proximo corredor que sai da mesma sala
};

struct SALA{
  char nome[30];          // nome da sala (sem espacos)
  int ehSaida;            // 1 = saida de emergencia, 0 = sala comum
  int x;                  // coluna onde a sala e desenhada (0 a LARG-1)
  int y;                  // linha onde a sala e desenhada (0 a ALT-1)
};

struct GRAFO{
  int numVertices;         // quantidade de salas
  struct SALA *salas;      // dados de cada sala (indice = numero do vertice)
  struct NODO **adjListas; // lista de corredores de cada sala
};

// "tela" do desenho: uma grade de caracteres, cada um com a sua cor
char tela[ ALT ][ LARG ];      // caractere de cada posicao
char corTela[ ALT ][ LARG ];   // cor de cada posicao: c=cinza r=vermelho v=verde a=azul y=amarelo m=magenta


/***********************************************/
/* Definicao das Funcoes                       */
/***********************************************/
struct NODO* criaNo( int destino, int tempo );                           // cria um corredor
struct GRAFO* criaGrafo( int vertices );                                 // cria o grafo vazio
void adicionaCorredor( struct GRAFO* g, int a, int b, int tempo );       // insere corredor de mao dupla
int buscaCorredor( struct GRAFO* g, int a, int b );                      // devolve o tempo do corredor a-b ou -1
void removeCorredor( struct GRAFO* g, int a, int b );                    // remove corredor de mao dupla (porta fechada)
void imprimeGrafo( struct GRAFO* g );                                    // mostra as listas de adjacencia
void liberaGrafo( struct GRAFO* g );                                     // libera a memoria
struct GRAFO* carregaPredio( char *arquivo, int **fogoOrigem, int *qtdFogo, int *pessoa ); // le o txt
void calculaDistancias( struct GRAFO* g, int *origens, int qtd, int *dist, int *anterior, int *tempoFogo, int usaFogo ); // Dijkstra
int montaRota( int *anterior, int inicio, int fim, int *rota );          // reconstroi o caminho
void desenhaPredio( struct GRAFO* g, int *tempoFogo, int tick, int pessoaSala, int pessoaX, int pessoaY, int *rota, int tamRota ); // desenho do grafo
void pausa( int milissegundos );                                         // espera no modo automatico


/************************************************
 * criaNo                                       *
 * objetivo: cria um novo corredor              *
 * entrada : sala de destino e tempo            *
 * saida   : nodo criado                        *
 ************************************************/
struct NODO* criaNo( int destino, int tempo ){
  struct NODO* no = ( struct NODO* ) malloc( sizeof( struct NODO ) );  // aloca o corredor
  no->vertice = destino;   // guarda a sala onde o corredor termina
  no->tempo = tempo;       // guarda o tempo de travessia
  no->prox = NULL;         // ainda nao tem proximo
  return no;
}


/************************************************
 * criaGrafo                                    *
 * objetivo: cria o grafo vazio                 *
 * entrada : numero de salas                    *
 * saida   : grafo criado                       *
 ************************************************/
struct GRAFO* criaGrafo( int vertices ){
  struct GRAFO* g = ( struct GRAFO* ) malloc( sizeof( struct GRAFO ) );  // aloca o grafo
  if( g == NULL ){
    printf( "\n Nao foi possivel alocar memoria!" );
    return NULL;
  }
  g->numVertices = vertices;  // guarda a quantidade de salas
  g->salas = ( struct SALA* ) malloc( vertices * sizeof( struct SALA ) );          // dados das salas
  g->adjListas = ( struct NODO** ) malloc( vertices * sizeof( struct NODO* ) );    // lista de corredores de cada sala
  int i;
  for( i = 0; i < vertices; i++ ){
    g->adjListas[ i ] = NULL;        // comeca sem nenhum corredor
    g->salas[ i ].nome[ 0 ] = '\0';  // nome vazio
    g->salas[ i ].ehSaida = 0;       // por padrao nao e saida
    g->salas[ i ].x = 0;
    g->salas[ i ].y = 0;
  }
  return g;
}


/************************************************
 * adicionaCorredor                             *
 * objetivo: insere um corredor de mao dupla    *
 * entrada : grafo, salas a e b, tempo          *
 * saida   : grafo alterado (por referencia)    *
 ************************************************/
void adicionaCorredor( struct GRAFO* g, int a, int b, int tempo ){
  struct NODO* no = criaNo( b, tempo );  // corredor de a para b
  no->prox = g->adjListas[ a ];          // encaixa no inicio da lista de a
  g->adjListas[ a ] = no;

  no = criaNo( a, tempo );               // corredor de volta, de b para a
  no->prox = g->adjListas[ b ];          // encaixa no inicio da lista de b
  g->adjListas[ b ] = no;
}


/************************************************
 * buscaCorredor                                *
 * objetivo: procura o corredor entre a e b     *
 * entrada : grafo, salas a e b                 *
 * saida   : tempo do corredor ou -1 se nao existe *
 ************************************************/
int buscaCorredor( struct GRAFO* g, int a, int b ){
  struct NODO* temp = g->adjListas[ a ];  // comeca no primeiro corredor de a
  while( temp != NULL ){                  // percorre a lista
    if( temp->vertice == b )              // achou o corredor para b
      return temp->tempo;
    temp = temp->prox;                    // vai para o proximo corredor
  }
  return -1;                              // nao existe
}


/************************************************
 * removeUmaPonta                               *
 * objetivo: remove da lista de a o corredor para b *
 * entrada : grafo, salas a e b                 *
 * saida   : grafo alterado                     *
 ************************************************/
static void removeUmaPonta( struct GRAFO* g, int a, int b ){
  struct NODO* atual = g->adjListas[ a ];  // corredor sendo examinado
  struct NODO* anterior = NULL;            // corredor logo antes dele
  while( atual != NULL ){
    if( atual->vertice == b ){             // achou o corredor a remover
      if( anterior == NULL )
        g->adjListas[ a ] = atual->prox;   // era o primeiro da lista
      else
        anterior->prox = atual->prox;      // religa a lista pulando ele
      free( atual );                       // libera a memoria
      return;
    }
    anterior = atual;
    atual = atual->prox;
  }
}


/************************************************
 * removeCorredor                               *
 * objetivo: remove corredor de mao dupla (porta fechada) *
 * entrada : grafo, salas a e b                 *
 * saida   : grafo alterado                     *
 ************************************************/
void removeCorredor( struct GRAFO* g, int a, int b ){
  removeUmaPonta( g, a, b );  // tira a ida
  removeUmaPonta( g, b, a );  // tira a volta
}


/************************************************
 * imprimeGrafo                                 *
 * objetivo: mostrar as listas de adjacencia    *
 * entrada : grafo                              *
 * saida   : nenhuma                            *
 ************************************************/
void imprimeGrafo( struct GRAFO* g ){
  int i;
  printf( "\n Predio lido (salas = pontos, corredores = ligacoes; cada corredor aparece nas duas salas):\n" );
  for( i = 0; i < g->numVertices; i++ ){
    printf( "\n %s%s", g->salas[ i ].nome, g->salas[ i ].ehSaida ? " (SAIDA)" : "" );
    struct NODO* temp = g->adjListas[ i ];
    while( temp != NULL ){                    // cada nodo da lista e um corredor que sai desta sala
      printf( "\n    corredor de %d min ate %s", temp->tempo, g->salas[ temp->vertice ].nome );
      temp = temp->prox;
    }
  }
  printf( "\n" );
}


/************************************************
 * liberaGrafo                                  *
 * objetivo: devolver a memoria do grafo        *
 * entrada : grafo                              *
 * saida   : nenhuma                            *
 ************************************************/
void liberaGrafo( struct GRAFO* g ){
  int i;
  for( i = 0; i < g->numVertices; i++ ){
    struct NODO* temp = g->adjListas[ i ];
    while( temp != NULL ){
      struct NODO* lixo = temp;  // guarda o corredor a apagar
      temp = temp->prox;         // anda antes de apagar
      free( lixo );
    }
  }
  free( g->adjListas );
  free( g->salas );
  free( g );
}


/************************************************
 * carregaPredio                                *
 * objetivo: ler o predio de um arquivo txt     *
 * entrada : nome do arquivo                    *
 * saida   : grafo; fogoOrigem, qtdFogo e pessoa por referencia *
 * formato : numero de salas                    *
 *           uma linha por sala: nome ehSaida x y *
 *           numero de corredores               *
 *           uma linha por corredor: a b tempo  *
 *           numero de origens do fogo e as salas *
 *           sala onde a pessoa comeca          *
 ************************************************/


struct GRAFO* carregaPredio( char *arquivo, int **fogoOrigem, int *qtdFogo, int *pessoa ){
  *fogoOrigem = NULL;
  FILE *f = fopen( arquivo, "r" );

  if( f == NULL ){
    printf( "\n Nao foi possivel abrir %s\n", arquivo );
    return NULL;
  }

  int n = 0, i, qtdCorredores = 0;

  if( fscanf( f, "%d", &n ) != 1 || n <= 0 ){
    printf( "\n Arquivo vazio ou fora do formato (a 1a linha deve ser o numero de salas).\n" );
    fclose( f );
    return NULL;
  }

  struct GRAFO* g = criaGrafo( n );

  for( i = 0; i < n; i++ ){
    if( fscanf( f, "%29s %d %d %d",
        g->salas[ i ].nome,
        &g->salas[ i ].ehSaida,
        &g->salas[ i ].x,
        &g->salas[ i ].y ) != 4 ){

      printf( "\n Erro na sala %d: esperado 'nome ehSaida x y'.\n", i );
      fclose( f );
      liberaGrafo( g );
      return NULL;
    }
  }

  if( fscanf( f, "%d", &qtdCorredores ) != 1 ){
    printf( "\n Faltou a quantidade de corredores.\n" );
    fclose( f );
    liberaGrafo( g );
    return NULL;
  }

  for( i = 0; i < qtdCorredores; i++ ){
    int a, b, t;

    if( fscanf( f, "%d %d %d", &a, &b, &t ) != 3 ||
        a < 0 || a >= n || b < 0 || b >= n ||
        a == b || t <= 0 ){

      printf( "\n Erro no corredor %d: esperado 'salaA salaB tempo' com salas entre 0 e %d.\n", i, n - 1 );
      fclose( f );
      liberaGrafo( g );
      return NULL;
    }

    adicionaCorredor( g, a, b, t );
  }

  if( fscanf( f, "%d", qtdFogo ) != 1 || *qtdFogo < 0 ){
    printf( "\n Faltou a quantidade de origens do fogo.\n" );
    fclose( f );
    liberaGrafo( g );
    return NULL;
  }

  *fogoOrigem = ( int* ) malloc( ( *qtdFogo + 1 ) * sizeof( int ) );

  for( i = 0; i < *qtdFogo; i++ ){
    if( fscanf( f, "%d", &( *fogoOrigem )[ i ] ) != 1 ||
        ( *fogoOrigem )[ i ] < 0 || ( *fogoOrigem )[ i ] >= n ){

      printf( "\n Origem do fogo invalida.\n" );
      fclose( f );
      liberaGrafo( g );
      free( *fogoOrigem );
      *fogoOrigem = NULL;
      return NULL;
    }
  }

  if( fscanf( f, "%d", pessoa ) != 1 ||
      *pessoa < 0 || *pessoa >= n ){

    printf( "\n Sala inicial da pessoa invalida.\n" );
    fclose( f );
    liberaGrafo( g );
    free( *fogoOrigem );
    *fogoOrigem = NULL;
    return NULL;
  }

  fclose( f );
  return g;
}




/************************************************
 * calculaDistancias                            *
 * objetivo: Dijkstra a partir de uma ou mais origens *
 * entrada : grafo, origens, qtd, usaFogo       *
 *           usaFogo = 0: calcula o tempo do fogo (sem restricao) *
 *           usaFogo = 1: calcula a rota da pessoa; so entra em uma *
 *                        sala se chegar ANTES do fogo (tempoFogo) *
 * saida   : dist (menor tempo ate cada sala), anterior (caminho) *
 ************************************************/
void calculaDistancias( struct GRAFO* g, int *origens, int qtd, int *dist, int *anterior, int *tempoFogo, int usaFogo ){
  int n = g->numVertices;
  int *fechado = ( int* ) calloc( n, sizeof( int ) );  // 1 = sala ja definitiva
  int i;
  for( i = 0; i < n; i++ ){
    dist[ i ] = INF;      // ninguem foi alcancado ainda
    anterior[ i ] = -1;   // sem caminho
  }
  for( i = 0; i < qtd; i++ )
    dist[ origens[ i ] ] = 0;  // as origens comecam no tempo zero

  while( 1 ){
    int u = -1, k;
    for( k = 0; k < n; k++ )   // escolhe a sala aberta com menor tempo
      if( !fechado[ k ] && dist[ k ] < INF && ( u == -1 || dist[ k ] < dist[ u ] ) )
        u = k;
    if( u == -1 ) break;       // nao ha mais salas alcancaveis
    fechado[ u ] = 1;

    struct NODO* c = g->adjListas[ u ];  // percorre os corredores de u
    while( c != NULL ){
      int novo = dist[ u ] + c->tempo;   // tempo ao chegar na sala vizinha
      int permitido = 1;
      if( usaFogo && novo >= tempoFogo[ c->vertice ] )
        permitido = 0;                   // regra: chegar no mesmo minuto do fogo conta como fogo
      if( permitido && novo < dist[ c->vertice ] ){
        dist[ c->vertice ] = novo;       // achou um caminho melhor
        anterior[ c->vertice ] = u;
      }
      c = c->prox;
    }
  }
  free( fechado );
}


/************************************************
 * montaRota                                    *
 * objetivo: reconstruir o caminho do inicio ate o fim *
 * entrada : vetor anterior, inicio e fim       *
 * saida   : rota (salas na ordem); devolve o tamanho *
 ************************************************/
int montaRota( int *anterior, int inicio, int fim, int *rota ){
  int temp[ 200 ], tam = 0, atual = fim;
  while( atual != -1 && tam < 200 ){   // anda de tras para frente
    temp[ tam++ ] = atual;
    if( atual == inicio ) break;
    atual = anterior[ atual ];
  }
  int i;
  for( i = 0; i < tam; i++ )           // inverte para ficar do inicio ao fim
    rota[ i ] = temp[ tam - 1 - i ];
  return tam;
}


/************************************************
 * pausa                                        *
 * objetivo: esperar entre os ticks (modo automatico) *
 ************************************************/
void pausa( int ms ){
#ifdef _WIN32
  Sleep( ms );
#else
  usleep( ms * 1000 );
#endif
}


/************************************************
 * funcoes do desenho (grade de caracteres)     *
 ************************************************/

// limpaTela: deixa a grade toda vazia e cinza
void limpaTela( void ){
  int i, j;
  for( i = 0; i < ALT; i++ )
    for( j = 0; j < LARG; j++ ){
      tela[ i ][ j ] = ' ';
      corTela[ i ][ j ] = 'c';
    }
}

// pinta: escreve um caractere colorido na posicao (x, y), ignorando o que sai da grade
void pinta( int x, int y, char c, char cor ){
  if( x < 0 || x >= LARG || y < 0 || y >= ALT ) return;
  tela[ y ][ x ] = c;
  corTela[ y ][ x ] = cor;
}

// escreveTexto: escreve uma palavra a partir de (x, y)
void escreveTexto( int x, int y, const char *s, char cor ){
  int k;
  for( k = 0; s[ k ] != '\0'; k++ )
    pinta( x + k, y, s[ k ], cor );
}

// desenhaLinha: liga dois pontos com uma linha de caracteres (algoritmo de Bresenham)
// o simbolo escolhido ( - | / \ ) depende da inclinacao; a letra do terminal e ~2x mais alta que larga
void desenhaLinha( int x0, int y0, int x1, int y1, char cor ){
  int dx = abs( x1 - x0 ), dy = abs( y1 - y0 );
  int a = dx, b = 2 * dy;
  char simbolo;
  if( dy == 0 ) simbolo = '-';
  else if( dx == 0 ) simbolo = '|';
  else if( a > 2 * b ) simbolo = '-';
  else if( b > 2 * a ) simbolo = '|';
  else simbolo = ( ( x1 > x0 ) == ( y1 > y0 ) ) ? '\\' : '/';

  int sx = ( x0 < x1 ) ? 1 : -1;
  int sy = ( y0 < y1 ) ? 1 : -1;
  int err = dx - dy;
  while( 1 ){
    pinta( x0, y0, simbolo, cor );
    if( x0 == x1 && y0 == y1 ) break;
    int e2 = 2 * err;
    if( e2 > -dy ){ err -= dy; x0 += sx; }
    if( e2 < dx ){ err += dx; y0 += sy; }
  }
}

// arestaNaRota: 1 se o corredor a-b faz parte da rota da pessoa
int arestaNaRota( int *rota, int tamRota, int a, int b ){
  int k;
  for( k = 0; k + 1 < tamRota; k++ )
    if( ( rota[ k ] == a && rota[ k + 1 ] == b ) || ( rota[ k ] == b && rota[ k + 1 ] == a ) )
      return 1;
  return 0;
}

// salaNaRota: 1 se a sala faz parte da rota
int salaNaRota( int *rota, int tamRota, int s ){
  int k;
  for( k = 0; k < tamRota; k++ )
    if( rota[ k ] == s ) return 1;
  return 0;
}

// codigoCor: traduz a letra da cor para o codigo ANSI do terminal
const char* codigoCor( char cor ){
  switch( cor ){
    case 'r': return "\033[91m";  // vermelho: fogo
    case 'v': return "\033[92m";  // verde: saida
    case 'a': return "\033[96m";  // azul claro: pessoa
    case 'y': return "\033[93m";  // amarelo: rota
    case 'm': return "\033[95m";  // magenta: fogo avancando no corredor
    default : return "\033[90m";  // cinza: normal
  }
}


/************************************************
 * desenhaPredio                                *
 * objetivo: desenhar o grafo do predio em um minuto *
 *   vertice: vermelho = em chamas, azul = pessoa (@), *
 *            verde = saida [ ], amarelo = rota, cinza = normal *
 *   aresta : vermelho = corredor queimado, magenta = fogo entrando, *
 *            amarelo = rota da pessoa, cinza = normal *
 * entrada : grafo, tempoFogo, minuto, rota     *
 *           pessoaSala = sala onde a pessoa esta, ou -1 se ela esta andando em um corredor *
 *           pessoaX, pessoaY = ponto do desenho onde ela esta (usado quando pessoaSala = -1) *
 * saida   : desenho impresso na tela           *
 ************************************************/
void desenhaPredio( struct GRAFO* g, int *tempoFogo, int tick, int pessoaSala, int pessoaX, int pessoaY, int *rota, int tamRota ){
  int i, j;
  limpaTela();

  // 1) corredores (cada um uma vez: so quando i < vizinho)
  for( i = 0; i < g->numVertices; i++ ){
    struct NODO* c = g->adjListas[ i ];
    while( c != NULL ){
      int b = c->vertice;
      if( i < b ){
        int queimaA = ( tempoFogo[ i ] <= tick );
        int queimaB = ( tempoFogo[ b ] <= tick );
        char cor = 'c';                                     // normal
        if( queimaA != queimaB ) cor = 'm';                 // fogo entrando no corredor
        if( arestaNaRota( rota, tamRota, i, b ) ) cor = 'y';// rota da pessoa
        if( queimaA && queimaB ) cor = 'r';                 // corredor queimado
        int x0 = g->salas[ i ].x, y0 = g->salas[ i ].y;
        int x1 = g->salas[ b ].x, y1 = g->salas[ b ].y;
        desenhaLinha( x0, y0, x1, y1, cor );
        char peso[ 12 ];
        sprintf( peso, "%d", c->tempo );                    // tempo escrito no meio da linha
        escreveTexto( ( x0 + x1 ) / 2, ( y0 + y1 ) / 2, peso, cor );
      }
      c = c->prox;
    }
  }

  // 2) salas, por cima das linhas
  for( i = 0; i < g->numVertices; i++ ){
    char cor = 'c';
    if( salaNaRota( rota, tamRota, i ) ) cor = 'y';
    if( g->salas[ i ].ehSaida ) cor = 'v';
    if( i == pessoaSala ) cor = 'a';
    if( tempoFogo[ i ] <= tick ) cor = 'r';                 // fogo vence as outras cores

    char rotulo[ 40 ];
    char abre = g->salas[ i ].ehSaida ? '[' : '(';
    char fecha = g->salas[ i ].ehSaida ? ']' : ')';
    sprintf( rotulo, "%c%s%s%c", abre, ( i == pessoaSala ) ? "@" : "", g->salas[ i ].nome, fecha );
    escreveTexto( g->salas[ i ].x - ( int ) strlen( rotulo ) / 2, g->salas[ i ].y, rotulo, cor );
  }

  // 2b) pessoa andando em um corredor: marca o @ no ponto da linha onde ela esta
  if( pessoaSala == -1 )
    pinta( pessoaX, pessoaY, '@', 'a' );

  // 3) imprime a grade, trocando de cor so quando a cor muda
  for( i = 0; i < ALT; i++ ){
    char atual = 0;
    for( j = 0; j < LARG; j++ ){
      if( tela[ i ][ j ] != ' ' && corTela[ i ][ j ] != atual ){
        printf( "%s", codigoCor( corTela[ i ][ j ] ) );
        atual = corTela[ i ][ j ];
      }
      putchar( tela[ i ][ j ] );
    }
    printf( "\033[0m\n" );
  }
  printf( "\n Pontos: %s(sala)\033[0m  %s[saida]\033[0m  %s@voce\033[0m  %sem chamas\033[0m", codigoCor( 'c' ), codigoCor( 'v' ), codigoCor( 'a' ), codigoCor( 'r' ) );
  printf( "\n Linhas = corredores (numero = minutos): %snormal\033[0m  %srota\033[0m  %sfogo entrando\033[0m  %squeimado\033[0m\n",
          codigoCor( 'c' ), codigoCor( 'y' ), codigoCor( 'm' ), codigoCor( 'r' ) );
}


/***********************************************/
/* Programa Principal                          */
/***********************************************/
int main(){
  char arquivo[ 100 ];
  int modo, i;
  int *fogoOrigem = NULL, qtdFogo = 0, pessoa = 0;

  system( "" );  // truque: liga as cores ANSI no terminal do Windows 10/11

  printf( " Nome do arquivo do predio (ex.: predio1.txt): " );
  scanf( "%99s", arquivo );

  struct GRAFO* g = carregaPredio( arquivo, &fogoOrigem, &qtdFogo, &pessoa );  // monta o grafo
  if( g == NULL ) return 1;                                                  // arquivo invalido
  imprimeGrafo( g );                                                         // mostra o predio lido

  printf( "\n Modo: 1 = manual (Enter a cada minuto), 2 = automatico: " );
  scanf( "%d", &modo );

  int n = g->numVertices;
  int *tempoFogo = ( int* ) malloc( n * sizeof( int ) );     // minuto em que o fogo chega em cada sala
  int *anteriorFogo = ( int* ) malloc( n * sizeof( int ) );
  int *dist = ( int* ) malloc( n * sizeof( int ) );          // menor tempo da pessoa ate cada sala
  int *anterior = ( int* ) malloc( n * sizeof( int ) );
  int *rota = ( int* ) malloc( n * sizeof( int ) );

  // 1) quando o fogo chega em cada sala (Dijkstra com varias origens)
  calculaDistancias( g, fogoOrigem, qtdFogo, tempoFogo, anteriorFogo, NULL, 0 );

  // 2) rota da pessoa: so passa por salas que alcanca antes do fogo
  //    a sala de partida e especial: se ja esta em chamas, a pessoa sai mesmo assim
  int tempoSalvo = tempoFogo[ pessoa ];
  tempoFogo[ pessoa ] = INF;                       // libera a sala de partida para o calculo
  calculaDistancias( g, &pessoa, 1, dist, anterior, tempoFogo, 1 );
  tempoFogo[ pessoa ] = tempoSalvo;                // devolve o valor real para a simulacao

  // 3) escolhe a saida segura mais rapida
  int melhorSaida = -1;
  for( i = 0; i < n; i++ )
    if( g->salas[ i ].ehSaida && dist[ i ] < INF && ( melhorSaida == -1 || dist[ i ] < dist[ melhorSaida ] ) )
      melhorSaida = i;

  int tamRota = 0;
  char resumo[ 600 ];                              // texto da rota, mostrado em todo quadro
  if( melhorSaida == -1 ){
    sprintf( resumo, " SEM ROTA SEGURA: nenhuma saida pode ser alcancada antes do fogo." );
  } else {
    tamRota = montaRota( anterior, pessoa, melhorSaida, rota );
    if( tempoFogo[ melhorSaida ] >= INF )
      sprintf( resumo, " Rota segura (%d min, o fogo nao chega na saida): ", dist[ melhorSaida ] );
    else
      sprintf( resumo, " Rota segura (%d min, folga de %d min): ", dist[ melhorSaida ], tempoFogo[ melhorSaida ] - dist[ melhorSaida ] );
    for( i = 0; i < tamRota; i++ ){
      strcat( resumo, g->salas[ rota[ i ] ].nome );
      if( i < tamRota - 1 ) strcat( resumo, " -> " );
    }
  }
  printf( "\n%s\n", resumo );

  // 4) simulacao minuto a minuto: o fogo se espalha e a pessoa segue a rota
  int ultimoTick = 0;
  for( i = 0; i < n; i++ )
    if( tempoFogo[ i ] < INF && tempoFogo[ i ] > ultimoTick ) ultimoTick = tempoFogo[ i ];
  if( melhorSaida != -1 && dist[ melhorSaida ] > ultimoTick ) ultimoTick = dist[ melhorSaida ];

  int tick, pos = pessoa, passo = 0;
  getchar();  // consome o Enter que sobrou do scanf
  printf( "\n [Enter] para iniciar a simulacao..." );
  getchar();
  for( tick = 0; tick <= ultimoTick; tick++ ){
    // a pessoa avanca na rota conforme o tempo acumulado (dist) de cada sala
    while( tamRota > 0 && passo + 1 < tamRota && dist[ rota[ passo + 1 ] ] <= tick )
      passo++;
    if( tamRota > 0 ) pos = rota[ passo ];

    // a pessoa sai de cada sala assim que chega; entre duas salas ela esta andando no corredor
    int pessoaSala = pos, px = g->salas[ pos ].x, py = g->salas[ pos ].y;
    int proxima = -1;
    if( tamRota > 0 && passo + 1 < tamRota && tick > dist[ pos ] ){
      proxima = rota[ passo + 1 ];                         // sala para onde ela esta indo
      int saiu = dist[ pos ], chega = dist[ proxima ];     // minuto em que saiu e minuto em que chega
      px = g->salas[ pos ].x + ( g->salas[ proxima ].x - g->salas[ pos ].x ) * ( tick - saiu ) / ( chega - saiu );
      py = g->salas[ pos ].y + ( g->salas[ proxima ].y - g->salas[ pos ].y ) * ( tick - saiu ) / ( chega - saiu );
      pessoaSala = -1;                                     // -1 = no corredor, fora de qualquer sala
    }

#ifdef _WIN32
    system( "cls" );    // limpa a tela para parecer animacao
#else
    system( "clear" );
#endif
    printf( "\n === Minuto %d ===\n\n", tick );
    desenhaPredio( g, tempoFogo, tick, pessoaSala, px, py, rota, tamRota );
    printf( "\n%s\n", resumo );

    if( tamRota > 0 && pos == melhorSaida && pessoaSala != -1 ){
      printf( "\n Voce chegou na saida %s! Evacuacao concluida.\n", g->salas[ pos ].nome );
      break;
    }
    if( pessoaSala == -1 )
      printf( "\n Voce esta no corredor %s -> %s.\n", g->salas[ pos ].nome, g->salas[ proxima ].nome );
    else
      printf( "\n Voce esta em %s.\n", g->salas[ pos ].nome );
    if( pessoaSala != -1 && tempoFogo[ pos ] <= tick )
      printf( " ATENCAO: voce esta em uma sala em chamas!\n" );
    if( modo == 1 ){
      printf( "\n [Enter] para o proximo minuto..." );
      getchar();
    } else {
      pausa( 1500 );  // modo automatico: 1,5 segundo por minuto
    }
  }

  free( fogoOrigem ); free( tempoFogo ); free( anteriorFogo );
  free( dist ); free( anterior ); free( rota );
  liberaGrafo( g );
  return 0;
}
