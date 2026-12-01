/***********************************************/
/* PED - Estrutura de Dados e Programacao      */
/* FugaSafe: rota de fuga segura em incendio   */
/* Grafo ponderado com lista de adjacencia:    */
/*   salas e saidas = vertices                 */
/*   corredores     = arestas (peso = minutos) */
/***********************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h> // Sleep
#else
#include <unistd.h>  // usleep
#endif

#define INF 1000000  // "nunca": o fogo nao chega ou nao existe caminho
#define LARG 100     // largura do desenho, em colunas do terminal
#define ALT 22       // altura do desenho, em linhas do terminal


/***********************************************/
/* Definicao dos Registros e da Estrutura      */
/***********************************************/
struct NODO{
  int vertice;            // sala onde este corredor termina
  int tempo;              // minutos para atravessar o corredor (peso da aresta)
  struct NODO *prox;      // proximo corredor que sai da mesma sala
};

struct SALA{
  char nome[30];
  int ehSaida;            // 1 = saida de emergencia
  int x;                  // posicao da sala no desenho (coluna)
  int y;                  // posicao da sala no desenho (linha)
};

struct GRAFO{
  int numVertices;
  struct SALA *salas;      // indice = numero do vertice
  struct NODO **adjListas; // lista de corredores de cada sala
};

// grade do desenho: um caractere e uma cor por posicao
// cores: c=cinza r=vermelho v=verde a=azul y=amarelo m=magenta
char tela[ ALT ][ LARG ];
char corTela[ ALT ][ LARG ];


/***********************************************/
/* Definicao das Funcoes                       */
/***********************************************/
struct NODO* criaNo( int destino, int tempo );
struct GRAFO* criaGrafo( int vertices );
void adicionaCorredor( struct GRAFO* g, int a, int b, int tempo );
void imprimeGrafo( struct GRAFO* g );
void liberaGrafo( struct GRAFO* g );
struct GRAFO* carregaPredio( char *arquivo, int **fogoOrigem, int *qtdFogo, int *pessoa );
void calculaDistancias( struct GRAFO* g, int *origens, int qtd, int *dist, int *anterior, int *tempoFogo, int usaFogo );
int montaRota( int *anterior, int inicio, int fim, int *rota );
void desenhaPredio( struct GRAFO* g, int *tempoFogo, int tick, int pessoaSala, int pessoaX, int pessoaY, int *rota, int tamRota );
void pausa( int milissegundos );
void leLinha( char *s, int tam );
int leInteiro( const char *pergunta, int min, int max );


/***********************************************/
/* Operacoes basicas do grafo                  */
/***********************************************/

// cria um corredor (nodo da lista de adjacencia)
struct NODO* criaNo( int destino, int tempo ){
  struct NODO* no = ( struct NODO* ) malloc( sizeof( struct NODO ) );
  no->vertice = destino;
  no->tempo = tempo;
  no->prox = NULL;
  return no;
}


// cria o grafo com n salas e nenhum corredor
struct GRAFO* criaGrafo( int vertices ){
  struct GRAFO* g = ( struct GRAFO* ) malloc( sizeof( struct GRAFO ) );
  if( g == NULL ){
    printf( "\n Nao foi possivel alocar memoria!" );
    return NULL;
  }
  g->numVertices = vertices;
  g->salas = ( struct SALA* ) malloc( vertices * sizeof( struct SALA ) );
  g->adjListas = ( struct NODO** ) malloc( vertices * sizeof( struct NODO* ) );
  int i;
  for( i = 0; i < vertices; i++ ){
    g->adjListas[ i ] = NULL;
    g->salas[ i ].nome[ 0 ] = '\0';
    g->salas[ i ].ehSaida = 0;
    g->salas[ i ].x = 0;
    g->salas[ i ].y = 0;
  }
  return g;
}


// insere o corredor a-b nas duas listas, porque da para andar nos dois sentidos
// o nodo novo entra no inicio da lista
void adicionaCorredor( struct GRAFO* g, int a, int b, int tempo ){
  struct NODO* no = criaNo( b, tempo );
  no->prox = g->adjListas[ a ];
  g->adjListas[ a ] = no;

  no = criaNo( a, tempo );
  no->prox = g->adjListas[ b ];
  g->adjListas[ b ] = no;
}


// mostra a lista de adjacencia de cada sala
void imprimeGrafo( struct GRAFO* g ){
  int i;
  printf( "\n Predio lido (salas = pontos, corredores = ligacoes; cada corredor aparece nas duas salas):\n" );
  for( i = 0; i < g->numVertices; i++ ){
    printf( "\n %s%s", g->salas[ i ].nome, g->salas[ i ].ehSaida ? " (SAIDA)" : "" );
    struct NODO* temp = g->adjListas[ i ];
    while( temp != NULL ){
      printf( "\n    corredor de %d min ate %s", temp->tempo, g->salas[ temp->vertice ].nome );
      temp = temp->prox;
    }
  }
  printf( "\n" );
}


void liberaGrafo( struct GRAFO* g ){
  int i;
  for( i = 0; i < g->numVertices; i++ ){
    struct NODO* temp = g->adjListas[ i ];
    while( temp != NULL ){
      struct NODO* lixo = temp;
      temp = temp->prox;
      free( lixo );
    }
  }
  free( g->adjListas );
  free( g->salas );
  free( g );
}


/************************************************
 * carregaPredio: le o predio de um arquivo txt *
 * formato do arquivo:                          *
 *   numero de salas                            *
 *   uma linha por sala: nome ehSaida x y       *
 *   numero de corredores                       *
 *   uma linha por corredor: salaA salaB tempo  *
 *   numero de focos de fogo e as salas deles   *
 *   sala onde a pessoa comeca                  *
 * Se alguma linha estiver errada, mostra onde  *
 * e devolve NULL.                              *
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

    // o corredor precisa ligar duas salas diferentes que existem, com tempo positivo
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
 * calculaDistancias: Dijkstra a partir de uma  *
 * ou mais origens (todas comecam no minuto 0). *
 * E a mesma funcao para o fogo e para a pessoa:*
 *   usaFogo = 0: tempo que o fogo leva ate     *
 *                cada sala, sem restricao      *
 *   usaFogo = 1: rota da pessoa, que so entra  *
 *                numa sala se chegar ANTES do  *
 *                fogo (tempoFogo)              *
 * Saida: dist[] = menor tempo ate cada sala;   *
 *        anterior[] = de onde se chegou nela   *
 ************************************************/
void calculaDistancias( struct GRAFO* g, int *origens, int qtd, int *dist, int *anterior, int *tempoFogo, int usaFogo ){
  int n = g->numVertices;
  int *fechado = ( int* ) calloc( n, sizeof( int ) );  // 1 = menor tempo da sala ja e definitivo
  int i;
  for( i = 0; i < n; i++ ){
    dist[ i ] = INF;
    anterior[ i ] = -1;
  }
  for( i = 0; i < qtd; i++ )
    dist[ origens[ i ] ] = 0;

  while( 1 ){
    // escolhe a sala ainda aberta com o menor tempo
    int u = -1, k;
    for( k = 0; k < n; k++ )
      if( !fechado[ k ] && dist[ k ] < INF && ( u == -1 || dist[ k ] < dist[ u ] ) )
        u = k;
    if( u == -1 ) break;       // nao sobrou sala alcancavel
    fechado[ u ] = 1;

    // tenta melhorar o tempo de cada vizinho passando por u
    struct NODO* c = g->adjListas[ u ];
    while( c != NULL ){
      int novo = dist[ u ] + c->tempo;
      int permitido = 1;
      // regra do FugaSafe: chegar no mesmo minuto que o fogo conta como fogo
      if( usaFogo && novo >= tempoFogo[ c->vertice ] )
        permitido = 0;
      if( permitido && novo < dist[ c->vertice ] ){
        dist[ c->vertice ] = novo;
        anterior[ c->vertice ] = u;
      }
      c = c->prox;
    }
  }
  free( fechado );
}


// monta a rota do inicio ate o fim: anda de tras para frente pelo vetor anterior
// e depois inverte; devolve quantas salas a rota tem
int montaRota( int *anterior, int inicio, int fim, int *rota ){
  int temp[ 200 ], tam = 0, atual = fim;
  while( atual != -1 && tam < 200 ){
    temp[ tam++ ] = atual;
    if( atual == inicio ) break;
    atual = anterior[ atual ];
  }
  int i;
  for( i = 0; i < tam; i++ )
    rota[ i ] = temp[ tam - 1 - i ];
  return tam;
}


/***********************************************/
/* Entrada de dados e pausa                    */
/***********************************************/

void pausa( int ms ){
#ifdef _WIN32
  Sleep( ms );
#else
  usleep( ms * 1000 );
#endif
}


// le uma linha inteira do teclado, sem o Enter do final
void leLinha( char *s, int tam ){
  if( fgets( s, tam, stdin ) == NULL )
    exit( 0 );
  if( strchr( s, '\n' ) == NULL ){      // linha maior que o vetor: descarta o resto
    int c;
    while( ( c = getchar() ) != '\n' && c != EOF );
  }
  s[ strcspn( s, "\r\n" ) ] = '\0';
}


// le um numero entre min e max; repete a pergunta ate o usuario digitar certo
int leInteiro( const char *pergunta, int min, int max ){
  char linha[ 100 ], sobra;
  int n;
  while( 1 ){
    printf( "%s", pergunta );
    leLinha( linha, sizeof( linha ) );
    // aceita so um numero, sem nada sobrando (ex.: "2a" e invalido)
    if( sscanf( linha, "%d %c", &n, &sobra ) == 1 && n >= min && n <= max )
      return n;
    printf( " Valor invalido: digite um numero de %d a %d.\n", min, max );
  }
}


/***********************************************/
/* Desenho do predio no terminal               */
/***********************************************/

void limpaTela( void ){
  int i, j;
  for( i = 0; i < ALT; i++ )
    for( j = 0; j < LARG; j++ ){
      tela[ i ][ j ] = ' ';
      corTela[ i ][ j ] = 'c';
    }
}

// escreve um caractere colorido na grade, ignorando o que cai fora dela
void pinta( int x, int y, char c, char cor ){
  if( x < 0 || x >= LARG || y < 0 || y >= ALT ) return;
  tela[ y ][ x ] = c;
  corTela[ y ][ x ] = cor;
}

void escreveTexto( int x, int y, const char *s, char cor ){
  int k;
  for( k = 0; s[ k ] != '\0'; k++ )
    pinta( x + k, y, s[ k ], cor );
}

// liga dois pontos com uma linha de caracteres (algoritmo de Bresenham)
// o simbolo ( - | / \ ) depende da inclinacao; a letra do terminal e ~2x mais alta que larga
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

// 1 se o corredor a-b faz parte da rota da pessoa
int arestaNaRota( int *rota, int tamRota, int a, int b ){
  int k;
  for( k = 0; k + 1 < tamRota; k++ )
    if( ( rota[ k ] == a && rota[ k + 1 ] == b ) || ( rota[ k ] == b && rota[ k + 1 ] == a ) )
      return 1;
  return 0;
}

int salaNaRota( int *rota, int tamRota, int s ){
  int k;
  for( k = 0; k < tamRota; k++ )
    if( rota[ k ] == s ) return 1;
  return 0;
}

// traduz a letra da cor para o codigo de cor ANSI do terminal
const char* codigoCor( char cor ){
  switch( cor ){
    case 'r': return "\033[91m";  // vermelho: fogo
    case 'v': return "\033[92m";  // verde: saida
    case 'a': return "\033[96m";  // azul: pessoa
    case 'y': return "\033[93m";  // amarelo: rota
    case 'm': return "\033[95m";  // magenta: fogo entrando no corredor
    default : return "\033[90m";  // cinza: normal
  }
}


/************************************************
 * desenhaPredio: desenha o grafo no minuto tick*
 *   salas      : vermelho = em chamas, azul =  *
 *                pessoa (@), verde = saida,    *
 *                amarelo = rota                *
 *   corredores : vermelho = queimado, magenta =*
 *                fogo entrando, amarelo = rota *
 * pessoaSala = -1 quando a pessoa esta andando *
 * num corredor; ai ela e desenhada no ponto    *
 * (pessoaX, pessoaY) da linha.                 *
 ************************************************/
void desenhaPredio( struct GRAFO* g, int *tempoFogo, int tick, int pessoaSala, int pessoaX, int pessoaY, int *rota, int tamRota ){
  int i, j;
  limpaTela();

  // 1) corredores: cada um aparece nas duas listas, entao desenha so quando i < vizinho
  for( i = 0; i < g->numVertices; i++ ){
    struct NODO* c = g->adjListas[ i ];
    while( c != NULL ){
      int b = c->vertice;
      if( i < b ){
        int queimaA = ( tempoFogo[ i ] <= tick );
        int queimaB = ( tempoFogo[ b ] <= tick );
        char cor = 'c';
        if( queimaA != queimaB ) cor = 'm';
        if( arestaNaRota( rota, tamRota, i, b ) ) cor = 'y';
        if( queimaA && queimaB ) cor = 'r';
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

  // 2) salas, por cima das linhas; a cor do fogo vence as outras
  for( i = 0; i < g->numVertices; i++ ){
    char cor = 'c';
    if( salaNaRota( rota, tamRota, i ) ) cor = 'y';
    if( g->salas[ i ].ehSaida ) cor = 'v';
    if( i == pessoaSala ) cor = 'a';
    if( tempoFogo[ i ] <= tick ) cor = 'r';

    char rotulo[ 40 ];
    char abre = g->salas[ i ].ehSaida ? '[' : '(';
    char fecha = g->salas[ i ].ehSaida ? ']' : ')';
    sprintf( rotulo, "%c%s%s%c", abre, ( i == pessoaSala ) ? "@" : "", g->salas[ i ].nome, fecha );
    escreveTexto( g->salas[ i ].x - ( int ) strlen( rotulo ) / 2, g->salas[ i ].y, rotulo, cor );
  }

  if( pessoaSala == -1 )
    pinta( pessoaX, pessoaY, '@', 'a' );

  // 3) imprime a grade, trocando o codigo de cor so quando a cor muda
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
  char arquivo[ 260 ];   // 260 = tamanho maximo de um caminho no Windows
  int modo, i;
  int *fogoOrigem = NULL, qtdFogo = 0, pessoa = 0;

  struct GRAFO* g = NULL;

  system( "" );  // liga as cores ANSI no terminal do Windows 10/11

  printf( "\n === FugaSafe: rota de fuga segura em incendio ===\n" );

  while( g == NULL ){
    printf( "\n Nome do arquivo do predio (ex.: predio1.txt): " );
    leLinha( arquivo, sizeof( arquivo ) );
    g = carregaPredio( arquivo, &fogoOrigem, &qtdFogo, &pessoa );
  }
  imprimeGrafo( g );

  modo = leInteiro( "\n Modo: 1 = manual (Enter a cada minuto), 2 = automatico: ", 1, 2 );

  int n = g->numVertices;
  int *tempoFogo = ( int* ) malloc( n * sizeof( int ) );     // minuto em que o fogo chega em cada sala
  int *anteriorFogo = ( int* ) malloc( n * sizeof( int ) );
  int *dist = ( int* ) malloc( n * sizeof( int ) );          // menor tempo da pessoa ate cada sala
  int *anterior = ( int* ) malloc( n * sizeof( int ) );
  int *rota = ( int* ) malloc( n * sizeof( int ) );

  // 1) quando o fogo chega em cada sala (Dijkstra com varias origens)
  calculaDistancias( g, fogoOrigem, qtdFogo, tempoFogo, anteriorFogo, NULL, 0 );

  // 2) rota da pessoa: o mesmo Dijkstra, agora com a regra do fogo
  //    a sala de partida e liberada no calculo: se ja esta em chamas, a pessoa sai mesmo assim
  int tempoSalvo = tempoFogo[ pessoa ];
  tempoFogo[ pessoa ] = INF;
  calculaDistancias( g, &pessoa, 1, dist, anterior, tempoFogo, 1 );
  tempoFogo[ pessoa ] = tempoSalvo;

  // 3) a melhor saida e a saida segura alcancada em menos tempo
  int melhorSaida = -1;
  for( i = 0; i < n; i++ )
    if( g->salas[ i ].ehSaida && dist[ i ] < INF && ( melhorSaida == -1 || dist[ i ] < dist[ melhorSaida ] ) )
      melhorSaida = i;

  int tamRota = 0;
  char resumo[ 600 ];                              // texto da rota, mostrado em todo quadro
  if( melhorSaida == -1 ){
    // sem rota: descobre se foi o fogo ou se nao existe corredor ate uma saida,
    // rodando o Dijkstra de novo sem a regra do fogo
    int *distLivre = ( int* ) malloc( n * sizeof( int ) );
    int *anteriorLivre = ( int* ) malloc( n * sizeof( int ) );
    int alcancaSaida = 0;
    calculaDistancias( g, &pessoa, 1, distLivre, anteriorLivre, NULL, 0 );
    for( i = 0; i < n; i++ )
      if( g->salas[ i ].ehSaida && distLivre[ i ] < INF )
        alcancaSaida = 1;
    if( alcancaSaida )
      sprintf( resumo, " SEM ROTA SEGURA: o fogo chega antes de voce em todos os caminhos ate as saidas." );
    else
      sprintf( resumo, " SEM SAIDA: nao existe nenhum corredor ligando %s a uma saida.", g->salas[ pessoa ].nome );
    free( distLivre );
    free( anteriorLivre );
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
  //    ela dura ate o fogo parar de se espalhar ou a pessoa chegar na saida
  int ultimoTick = 0;
  for( i = 0; i < n; i++ )
    if( tempoFogo[ i ] < INF && tempoFogo[ i ] > ultimoTick ) ultimoTick = tempoFogo[ i ];
  if( melhorSaida != -1 && dist[ melhorSaida ] > ultimoTick ) ultimoTick = dist[ melhorSaida ];

  int tick, pos = pessoa, passo = 0, evacuou = 0;
  char enter[ 100 ];
  printf( "\n [Enter] para iniciar a simulacao..." );
  leLinha( enter, sizeof( enter ) );
  for( tick = 0; tick <= ultimoTick; tick++ ){
    // pos = ultima sala da rota que a pessoa ja alcancou ate este minuto
    while( tamRota > 0 && passo + 1 < tamRota && dist[ rota[ passo + 1 ] ] <= tick )
      passo++;
    if( tamRota > 0 ) pos = rota[ passo ];

    // entre duas salas a pessoa esta no corredor: calcula o ponto da linha
    // proporcional ao tempo que ja andou (pessoaSala = -1)
    int pessoaSala = pos, px = g->salas[ pos ].x, py = g->salas[ pos ].y;
    int proxima = -1;
    if( tamRota > 0 && passo + 1 < tamRota && tick > dist[ pos ] ){
      proxima = rota[ passo + 1 ];
      int saiu = dist[ pos ], chega = dist[ proxima ];
      px = g->salas[ pos ].x + ( g->salas[ proxima ].x - g->salas[ pos ].x ) * ( tick - saiu ) / ( chega - saiu );
      py = g->salas[ pos ].y + ( g->salas[ proxima ].y - g->salas[ pos ].y ) * ( tick - saiu ) / ( chega - saiu );
      pessoaSala = -1;
    }

#ifdef _WIN32
    system( "cls" );
#else
    system( "clear" );
#endif
    printf( "\n === Minuto %d ===\n\n", tick );
    desenhaPredio( g, tempoFogo, tick, pessoaSala, px, py, rota, tamRota );
    printf( "\n%s\n", resumo );

    if( tamRota > 0 && pos == melhorSaida && pessoaSala != -1 ){
      printf( "\n Voce chegou na saida %s! Evacuacao concluida.\n", g->salas[ pos ].nome );
      evacuou = 1;
      break;
    }
    if( pessoaSala == -1 )
      printf( "\n Voce esta no corredor %s -> %s.\n", g->salas[ pos ].nome, g->salas[ proxima ].nome );
    else
      printf( "\n Voce esta em %s.\n", g->salas[ pos ].nome );
    if( pessoaSala != -1 && tempoFogo[ pos ] <= tick ){
      printf( " ATENCAO: voce esta em uma sala em chamas!\n" );
      if( tamRota == 0 ) break;   // sem rota e o fogo ja chegou: a simulacao termina aqui
    }
    if( modo == 1 ){
      printf( "\n [Enter] para o proximo minuto..." );
      leLinha( enter, sizeof( enter ) );
    } else {
      pausa( 1500 );  // modo automatico: 1,5 segundo por minuto
    }
  }

  // 5) resultado final
  if( evacuou )
    printf( "\n %sDEU CERTO: voce saiu em seguranca pela %s.\033[0m\n", codigoCor( 'v' ), g->salas[ melhorSaida ].nome );
  else
    printf( "\n %sNAO DEU CERTO: voce nao conseguiu chegar a uma saida.\033[0m\n", codigoCor( 'r' ) );

  // espera o Enter: aberto com duplo clique, a janela fecharia na hora
  printf( "\n [Enter] para sair..." );
  leLinha( enter, sizeof( enter ) );

  free( fogoOrigem ); free( tempoFogo ); free( anteriorFogo );
  free( dist ); free( anterior ); free( rota );
  liberaGrafo( g );
  return 0;
}
