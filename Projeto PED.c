/***********************************************/
/* PED - Estrutura de Dados e Programacao      */
/* FugaSafe: rota de fuga segura em incendio   */
/*                                             */
/* O predio vira um grafo com lista de         */
/* adjacencia: as salas e as saidas sao os     */
/* vertices e os corredores sao as arestas,    */
/* com o tempo em minutos como peso.           */
/***********************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h> // pro Sleep
#else
#include <unistd.h>  // pro usleep
#endif

#define INF 1000000  // "infinito": o fogo nunca chega ou nao tem caminho
#define LARG 100     // largura do desenho no terminal
#define ALT 22       // altura do desenho no terminal


/***********************************************/
/* Definicao dos Registros e da Estrutura      */
/***********************************************/
struct NODO{
  int vertice;            // sala do outro lado do corredor
  int tempo;              // minutos pra atravessar o corredor (peso da aresta)
  struct NODO *prox;
};

struct SALA{
  char nome[30];
  int ehSaida;            // 1 se for saida de emergencia
  int x;                  // coluna da sala no desenho
  int y;                  // linha da sala no desenho
};

struct GRAFO{
  int numVertices;
  struct SALA *salas;      // dados de cada sala, o indice e o numero do vertice
  struct NODO **adjListas; // lista de corredores de cada sala
};

// o desenho e montado aqui antes de ir pra tela
// cada posicao guarda um caractere e a cor dele:
// c=cinza r=vermelho v=verde a=azul y=amarelo m=magenta
char tela[ ALT ][ LARG ];
char corTela[ ALT ][ LARG ];


/***********************************************/
/* Definicao das Funcoes                       */
/***********************************************/
struct NODO* criaNo( int destino, int tempo );
struct GRAFO* criaGrafo( int qtdSalas );
void adicionaCorredor( struct GRAFO* predio, int salaA, int salaB, int tempo );
void imprimeGrafo( struct GRAFO* predio );
void liberaGrafo( struct GRAFO* predio );
struct GRAFO* carregaPredio( char *nomeArquivo, int **focos, int *qtdFocos, int *salaInicial );
void calculaDistancias( struct GRAFO* predio, int *origens, int qtdOrigens, int *menorTempo, int *anterior, int *tempoFogo, int usaFogo );
int montaRota( int *anterior, int inicio, int fim, int *rota );
void desenhaPredio( struct GRAFO* predio, int *tempoFogo, int minuto, int pessoaSala, int pessoaX, int pessoaY, int *rota, int tamRota );
void pausa( int milissegundos );
void leLinha( char *texto, int tamanho );
int leInteiro( const char *pergunta, int min, int max );


/***********************************************/
/* Operacoes basicas do grafo                  */
/***********************************************/

// cria um no da lista, ou seja, um corredor
struct NODO* criaNo( int destino, int tempo ){
  struct NODO* novoNo = ( struct NODO* ) malloc( sizeof( struct NODO ) );
  novoNo->vertice = destino;
  novoNo->tempo = tempo;
  novoNo->prox = NULL;
  return novoNo;
}


// cria o grafo com as salas, ainda sem nenhum corredor
struct GRAFO* criaGrafo( int qtdSalas ){
  struct GRAFO* predio = ( struct GRAFO* ) malloc( sizeof( struct GRAFO ) );
  if( predio == NULL ){
    printf( "\n Nao foi possivel alocar memoria!" );
    return NULL;
  }
  predio->numVertices = qtdSalas;
  predio->salas = ( struct SALA* ) malloc( qtdSalas * sizeof( struct SALA ) );
  predio->adjListas = ( struct NODO** ) malloc( qtdSalas * sizeof( struct NODO* ) );
  int i;
  for( i = 0; i < qtdSalas; i++ ){
    predio->adjListas[ i ] = NULL;
    predio->salas[ i ].nome[ 0 ] = '\0';
    predio->salas[ i ].ehSaida = 0;
    predio->salas[ i ].x = 0;
    predio->salas[ i ].y = 0;
  }
  return predio;
}


// o corredor entra na lista das duas salas, porque da pra andar nos dois sentidos
// o no novo sempre vai pro inicio da lista
void adicionaCorredor( struct GRAFO* predio, int salaA, int salaB, int tempo ){
  struct NODO* corredor = criaNo( salaB, tempo );
  corredor->prox = predio->adjListas[ salaA ];
  predio->adjListas[ salaA ] = corredor;

  corredor = criaNo( salaA, tempo );
  corredor->prox = predio->adjListas[ salaB ];
  predio->adjListas[ salaB ] = corredor;
}


// mostra cada sala e os corredores que saem dela
void imprimeGrafo( struct GRAFO* predio ){
  int i;
  printf( "\n Predio lido (salas = pontos, corredores = ligacoes; cada corredor aparece nas duas salas):\n" );
  for( i = 0; i < predio->numVertices; i++ ){
    printf( "\n %s%s", predio->salas[ i ].nome, predio->salas[ i ].ehSaida ? " (SAIDA)" : "" );
    struct NODO* corredor = predio->adjListas[ i ];
    while( corredor != NULL ){
      printf( "\n    corredor de %d min ate %s", corredor->tempo, predio->salas[ corredor->vertice ].nome );
      corredor = corredor->prox;
    }
  }
  printf( "\n" );
}


// libera os nos de todas as listas e depois o resto do grafo
void liberaGrafo( struct GRAFO* predio ){
  int i;
  for( i = 0; i < predio->numVertices; i++ ){
    struct NODO* corredor = predio->adjListas[ i ];
    while( corredor != NULL ){
      struct NODO* lixo = corredor;
      corredor = corredor->prox;
      free( lixo );
    }
  }
  free( predio->adjListas );
  free( predio->salas );
  free( predio );
}


// le o predio do arquivo txt. O arquivo tem, nessa ordem:
//   quantidade de salas
//   uma linha por sala: nome ehSaida x y
//   quantidade de corredores
//   uma linha por corredor: salaA salaB tempo
//   quantidade de focos de fogo e a sala de cada um
//   sala onde a pessoa comeca
// se alguma coisa estiver errada, avisa onde e retorna NULL
struct GRAFO* carregaPredio( char *nomeArquivo, int **focos, int *qtdFocos, int *salaInicial ){
  *focos = NULL;
  FILE *arquivo = fopen( nomeArquivo, "r" );

  if( arquivo == NULL ){
    printf( "\n Nao foi possivel abrir %s\n", nomeArquivo );
    return NULL;
  }

  int qtdSalas = 0, i, qtdCorredores = 0;

  if( fscanf( arquivo, "%d", &qtdSalas ) != 1 || qtdSalas <= 0 ){
    printf( "\n Arquivo vazio ou fora do formato (a 1a linha deve ser o numero de salas).\n" );
    fclose( arquivo );
    return NULL;
  }

  struct GRAFO* predio = criaGrafo( qtdSalas );

  for( i = 0; i < qtdSalas; i++ ){
    if( fscanf( arquivo, "%29s %d %d %d",
        predio->salas[ i ].nome,
        &predio->salas[ i ].ehSaida,
        &predio->salas[ i ].x,
        &predio->salas[ i ].y ) != 4 ){

      printf( "\n Erro na sala %d: esperado 'nome ehSaida x y'.\n", i );
      fclose( arquivo );
      liberaGrafo( predio );
      return NULL;
    }
  }

  if( fscanf( arquivo, "%d", &qtdCorredores ) != 1 ){
    printf( "\n Faltou a quantidade de corredores.\n" );
    fclose( arquivo );
    liberaGrafo( predio );
    return NULL;
  }

  for( i = 0; i < qtdCorredores; i++ ){
    int salaA, salaB, tempo;

    // nao aceita sala que nao existe, corredor da sala pra ela mesma nem tempo zero ou negativo
    if( fscanf( arquivo, "%d %d %d", &salaA, &salaB, &tempo ) != 3 ||
        salaA < 0 || salaA >= qtdSalas || salaB < 0 || salaB >= qtdSalas ||
        salaA == salaB || tempo <= 0 ){

      printf( "\n Erro no corredor %d: esperado 'salaA salaB tempo' com salas entre 0 e %d.\n", i, qtdSalas - 1 );
      fclose( arquivo );
      liberaGrafo( predio );
      return NULL;
    }

    adicionaCorredor( predio, salaA, salaB, tempo );
  }

  if( fscanf( arquivo, "%d", qtdFocos ) != 1 || *qtdFocos < 0 ){
    printf( "\n Faltou a quantidade de origens do fogo.\n" );
    fclose( arquivo );
    liberaGrafo( predio );
    return NULL;
  }

  *focos = ( int* ) malloc( ( *qtdFocos + 1 ) * sizeof( int ) );

  for( i = 0; i < *qtdFocos; i++ ){
    if( fscanf( arquivo, "%d", &( *focos )[ i ] ) != 1 ||
        ( *focos )[ i ] < 0 || ( *focos )[ i ] >= qtdSalas ){

      printf( "\n Origem do fogo invalida.\n" );
      fclose( arquivo );
      liberaGrafo( predio );
      free( *focos );
      *focos = NULL;
      return NULL;
    }
  }

  if( fscanf( arquivo, "%d", salaInicial ) != 1 ||
      *salaInicial < 0 || *salaInicial >= qtdSalas ){

    printf( "\n Sala inicial da pessoa invalida.\n" );
    fclose( arquivo );
    liberaGrafo( predio );
    free( *focos );
    *focos = NULL;
    return NULL;
  }

  fclose( arquivo );
  return predio;
}


// Dijkstra. A gente usa a mesma funcao pro fogo e pra pessoa:
//   usaFogo = 0 -> calcula em quantos minutos o fogo chega em cada sala
//   usaFogo = 1 -> calcula a rota da pessoa, que so pode entrar numa sala
//                  se chegar antes do fogo (por isso recebe o tempoFogo)
// Pode ter mais de uma origem (varios focos), todas comecam no minuto 0.
// No final, menorTempo[] tem o menor tempo ate cada sala e anterior[]
// guarda de qual sala se chegou nela.
void calculaDistancias( struct GRAFO* predio, int *origens, int qtdOrigens, int *menorTempo, int *anterior, int *tempoFogo, int usaFogo ){
  int qtdSalas = predio->numVertices;
  int *visitada = ( int* ) calloc( qtdSalas, sizeof( int ) );  // 1 quando o tempo da sala ja nao muda mais
  int i;
  for( i = 0; i < qtdSalas; i++ ){
    menorTempo[ i ] = INF;
    anterior[ i ] = -1;
  }
  for( i = 0; i < qtdOrigens; i++ )
    menorTempo[ origens[ i ] ] = 0;

  while( 1 ){
    // pega a sala nao visitada com o menor tempo
    int atual = -1, sala;
    for( sala = 0; sala < qtdSalas; sala++ )
      if( !visitada[ sala ] && menorTempo[ sala ] < INF && ( atual == -1 || menorTempo[ sala ] < menorTempo[ atual ] ) )
        atual = sala;
    if( atual == -1 ) break;       // nao sobrou nenhuma sala que da pra alcancar
    visitada[ atual ] = 1;

    // ve se passando pela sala atual da pra chegar mais rapido nos vizinhos
    struct NODO* corredor = predio->adjListas[ atual ];
    while( corredor != NULL ){
      int tempoNovo = menorTempo[ atual ] + corredor->tempo;
      int permitido = 1;
      // a pessoa nao pode entrar se chegar junto ou depois do fogo
      if( usaFogo && tempoNovo >= tempoFogo[ corredor->vertice ] )
        permitido = 0;
      if( permitido && tempoNovo < menorTempo[ corredor->vertice ] ){
        menorTempo[ corredor->vertice ] = tempoNovo;
        anterior[ corredor->vertice ] = atual;
      }
      corredor = corredor->prox;
    }
  }
  free( visitada );
}


// o anterior[] da o caminho de tras pra frente (da saida ate a pessoa),
// entao a rota e montada ao contrario e depois invertida
// retorna quantas salas tem a rota
int montaRota( int *anterior, int inicio, int fim, int *rota ){
  int invertida[ 200 ], tamanho = 0, atual = fim;
  while( atual != -1 && tamanho < 200 ){
    invertida[ tamanho++ ] = atual;
    if( atual == inicio ) break;
    atual = anterior[ atual ];
  }
  int i;
  for( i = 0; i < tamanho; i++ )
    rota[ i ] = invertida[ tamanho - 1 - i ];
  return tamanho;
}


/***********************************************/
/* Entrada de dados e pausa                    */
/***********************************************/

void pausa( int milissegundos ){
#ifdef _WIN32
  Sleep( milissegundos );
#else
  usleep( milissegundos * 1000 );
#endif
}


// le uma linha do teclado e tira o Enter do final
void leLinha( char *texto, int tamanho ){
  if( fgets( texto, tamanho, stdin ) == NULL )
    exit( 0 );
  if( strchr( texto, '\n' ) == NULL ){      // digitou mais do que cabe: joga o resto fora
    int letra;
    while( ( letra = getchar() ) != '\n' && letra != EOF );
  }
  texto[ strcspn( texto, "\r\n" ) ] = '\0';
}


// fica perguntando ate a pessoa digitar um numero entre min e max
int leInteiro( const char *pergunta, int min, int max ){
  char linha[ 100 ], sobra;
  int numero;
  while( 1 ){
    printf( "%s", pergunta );
    leLinha( linha, sizeof( linha ) );
    // so aceita se for so o numero, "2a" por exemplo nao passa
    if( sscanf( linha, "%d %c", &numero, &sobra ) == 1 && numero >= min && numero <= max )
      return numero;
    printf( " Valor invalido: digite um numero de %d a %d.\n", min, max );
  }
}


/***********************************************/
/* Desenho do predio no terminal               */
/***********************************************/

// apaga o desenho anterior
void limpaTela( void ){
  int i, j;
  for( i = 0; i < ALT; i++ )
    for( j = 0; j < LARG; j++ ){
      tela[ i ][ j ] = ' ';
      corTela[ i ][ j ] = 'c';
    }
}

// coloca um caractere colorido na tela; se cair fora do desenho, ignora
void pinta( int x, int y, char caractere, char cor ){
  if( x < 0 || x >= LARG || y < 0 || y >= ALT ) return;
  tela[ y ][ x ] = caractere;
  corTela[ y ][ x ] = cor;
}

void escreveTexto( int x, int y, const char *texto, char cor ){
  int k;
  for( k = 0; texto[ k ] != '\0'; k++ )
    pinta( x + k, y, texto[ k ], cor );
}

// desenha o corredor entre duas salas (algoritmo de Bresenham)
// x e y comecam na primeira sala e vao andando ate (xFim, yFim)
// o simbolo ( - | / \ ) depende da inclinacao. A altura conta dobrado
// porque a letra no terminal e mais ou menos 2x mais alta que larga
void desenhaLinha( int x, int y, int xFim, int yFim, char cor ){
  int distX = abs( xFim - x ), distY = abs( yFim - y );
  int larguraLinha = distX, alturaLinha = 2 * distY;
  char simbolo;
  if( distY == 0 ) simbolo = '-';
  else if( distX == 0 ) simbolo = '|';
  else if( larguraLinha > 2 * alturaLinha ) simbolo = '-';
  else if( alturaLinha > 2 * larguraLinha ) simbolo = '|';
  else simbolo = ( ( xFim > x ) == ( yFim > y ) ) ? '\\' : '/';

  int passoX = ( x < xFim ) ? 1 : -1;
  int passoY = ( y < yFim ) ? 1 : -1;
  int erro = distX - distY;
  while( 1 ){
    pinta( x, y, simbolo, cor );
    if( x == xFim && y == yFim ) break;
    int erroDobrado = 2 * erro;
    if( erroDobrado > -distY ){ erro -= distY; x += passoX; }
    if( erroDobrado < distX ){ erro += distX; y += passoY; }
  }
}

// retorna 1 se o corredor entre salaA e salaB faz parte da rota
int arestaNaRota( int *rota, int tamRota, int salaA, int salaB ){
  int k;
  for( k = 0; k + 1 < tamRota; k++ )
    if( ( rota[ k ] == salaA && rota[ k + 1 ] == salaB ) || ( rota[ k ] == salaB && rota[ k + 1 ] == salaA ) )
      return 1;
  return 0;
}

// retorna 1 se a sala faz parte da rota
int salaNaRota( int *rota, int tamRota, int sala ){
  int k;
  for( k = 0; k < tamRota; k++ )
    if( rota[ k ] == sala ) return 1;
  return 0;
}

// troca a letra da cor pelo codigo ANSI que o terminal entende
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


// desenha o predio do jeito que ele esta naquele minuto
// salas: vermelho = pegando fogo, azul = pessoa (@), verde = saida, amarelo = rota
// corredores: vermelho = queimado, magenta = fogo chegando, amarelo = rota
// quando a pessoa esta no meio de um corredor, pessoaSala vem -1 e ela
// e desenhada no ponto (pessoaX, pessoaY)
void desenhaPredio( struct GRAFO* predio, int *tempoFogo, int minuto, int pessoaSala, int pessoaX, int pessoaY, int *rota, int tamRota ){
  int i, j;
  limpaTela();

  // 1) corredores. Cada um esta nas duas listas, entao so desenha quando i < vizinho pra nao repetir
  for( i = 0; i < predio->numVertices; i++ ){
    struct NODO* corredor = predio->adjListas[ i ];
    while( corredor != NULL ){
      int vizinho = corredor->vertice;
      if( i < vizinho ){
        int salaQueimando = ( tempoFogo[ i ] <= minuto );
        int vizinhoQueimando = ( tempoFogo[ vizinho ] <= minuto );
        char cor = 'c';
        if( salaQueimando != vizinhoQueimando ) cor = 'm';
        if( arestaNaRota( rota, tamRota, i, vizinho ) ) cor = 'y';
        if( salaQueimando && vizinhoQueimando ) cor = 'r';
        int xSala = predio->salas[ i ].x, ySala = predio->salas[ i ].y;
        int xVizinho = predio->salas[ vizinho ].x, yVizinho = predio->salas[ vizinho ].y;
        desenhaLinha( xSala, ySala, xVizinho, yVizinho, cor );
        char peso[ 12 ];
        sprintf( peso, "%d", corredor->tempo );                    // escreve os minutos no meio do corredor
        escreveTexto( ( xSala + xVizinho ) / 2, ( ySala + yVizinho ) / 2, peso, cor );
      }
      corredor = corredor->prox;
    }
  }

  // 2) salas, por cima dos corredores. Se estiver pegando fogo, o vermelho ganha das outras cores
  for( i = 0; i < predio->numVertices; i++ ){
    char cor = 'c';
    if( salaNaRota( rota, tamRota, i ) ) cor = 'y';
    if( predio->salas[ i ].ehSaida ) cor = 'v';
    if( i == pessoaSala ) cor = 'a';
    if( tempoFogo[ i ] <= minuto ) cor = 'r';

    char rotulo[ 40 ];
    char abre = predio->salas[ i ].ehSaida ? '[' : '(';
    char fecha = predio->salas[ i ].ehSaida ? ']' : ')';
    sprintf( rotulo, "%c%s%s%c", abre, ( i == pessoaSala ) ? "@" : "", predio->salas[ i ].nome, fecha );
    escreveTexto( predio->salas[ i ].x - ( int ) strlen( rotulo ) / 2, predio->salas[ i ].y, rotulo, cor );
  }

  if( pessoaSala == -1 )
    pinta( pessoaX, pessoaY, '@', 'a' );

  // 3) imprime a tela; o codigo da cor so e mandado quando a cor muda
  for( i = 0; i < ALT; i++ ){
    char corAtual = 0;
    for( j = 0; j < LARG; j++ ){
      if( tela[ i ][ j ] != ' ' && corTela[ i ][ j ] != corAtual ){
        printf( "%s", codigoCor( corTela[ i ][ j ] ) );
        corAtual = corTela[ i ][ j ];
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
  char nomeArquivo[ 260 ];   // 260 e o tamanho maximo de um caminho no Windows
  int modo, i;
  int *focos = NULL, qtdFocos = 0, salaInicial = 0;

  struct GRAFO* predio = NULL;

  system( "" );  // sem isso as cores nao aparecem no terminal do Windows

  printf( "\n === FugaSafe: rota de fuga segura em incendio ===\n" );

  while( predio == NULL ){
    printf( "\n Nome do arquivo do predio (ex.: predio1.txt): " );
    leLinha( nomeArquivo, sizeof( nomeArquivo ) );
    predio = carregaPredio( nomeArquivo, &focos, &qtdFocos, &salaInicial );
  }
  imprimeGrafo( predio );

  modo = leInteiro( "\n Modo: 1 = manual (Enter a cada minuto), 2 = automatico: ", 1, 2 );

  int qtdSalas = predio->numVertices;
  int *tempoFogo = ( int* ) malloc( qtdSalas * sizeof( int ) );       // minuto em que o fogo chega em cada sala
  int *anteriorFogo = ( int* ) malloc( qtdSalas * sizeof( int ) );
  int *tempoPessoa = ( int* ) malloc( qtdSalas * sizeof( int ) );     // menor tempo da pessoa ate cada sala
  int *anteriorPessoa = ( int* ) malloc( qtdSalas * sizeof( int ) );
  int *rota = ( int* ) malloc( qtdSalas * sizeof( int ) );

  // 1) primeiro ve quando o fogo chega em cada sala (Dijkstra comecando em todos os focos)
  calculaDistancias( predio, focos, qtdFocos, tempoFogo, anteriorFogo, NULL, 0 );

  // 2) depois a rota da pessoa, com o mesmo Dijkstra mas agora fugindo do fogo.
  //    A sala onde ela comeca fica liberada no calculo, senao, se o fogo ja
  //    estiver nela, a pessoa nem tenta sair
  int tempoSalvo = tempoFogo[ salaInicial ];
  tempoFogo[ salaInicial ] = INF;
  calculaDistancias( predio, &salaInicial, 1, tempoPessoa, anteriorPessoa, tempoFogo, 1 );
  tempoFogo[ salaInicial ] = tempoSalvo;

  // 3) a melhor saida e a saida segura que a pessoa alcanca mais rapido
  int melhorSaida = -1;
  for( i = 0; i < qtdSalas; i++ )
    if( predio->salas[ i ].ehSaida && tempoPessoa[ i ] < INF && ( melhorSaida == -1 || tempoPessoa[ i ] < tempoPessoa[ melhorSaida ] ) )
      melhorSaida = i;

  int tamRota = 0;
  char resumo[ 600 ];                              // texto da rota, aparece em todo minuto da simulacao
  if( melhorSaida == -1 ){
    // nao achou rota: roda o Dijkstra de novo ignorando o fogo pra saber
    // se o problema foi o fogo ou se nem existe corredor ate uma saida
    int *tempoSemFogo = ( int* ) malloc( qtdSalas * sizeof( int ) );
    int *anteriorSemFogo = ( int* ) malloc( qtdSalas * sizeof( int ) );
    int alcancaSaida = 0;
    calculaDistancias( predio, &salaInicial, 1, tempoSemFogo, anteriorSemFogo, NULL, 0 );
    for( i = 0; i < qtdSalas; i++ )
      if( predio->salas[ i ].ehSaida && tempoSemFogo[ i ] < INF )
        alcancaSaida = 1;
    if( alcancaSaida )
      sprintf( resumo, " SEM ROTA SEGURA: o fogo chega antes de voce em todos os caminhos ate as saidas." );
    else
      sprintf( resumo, " SEM SAIDA: nao existe nenhum corredor ligando %s a uma saida.", predio->salas[ salaInicial ].nome );
    free( tempoSemFogo );
    free( anteriorSemFogo );
  } else {
    tamRota = montaRota( anteriorPessoa, salaInicial, melhorSaida, rota );
    if( tempoFogo[ melhorSaida ] >= INF )
      sprintf( resumo, " Rota segura (%d min, o fogo nao chega na saida): ", tempoPessoa[ melhorSaida ] );
    else
      sprintf( resumo, " Rota segura (%d min, folga de %d min): ", tempoPessoa[ melhorSaida ], tempoFogo[ melhorSaida ] - tempoPessoa[ melhorSaida ] );
    for( i = 0; i < tamRota; i++ ){
      strcat( resumo, predio->salas[ rota[ i ] ].nome );
      if( i < tamRota - 1 ) strcat( resumo, " -> " );
    }
  }
  printf( "\n%s\n", resumo );

  // 4) simulacao minuto a minuto: o fogo vai se espalhando e a pessoa segue a rota.
  //    Vai ate o fogo parar de espalhar ou a pessoa chegar na saida
  int ultimoMinuto = 0;
  for( i = 0; i < qtdSalas; i++ )
    if( tempoFogo[ i ] < INF && tempoFogo[ i ] > ultimoMinuto ) ultimoMinuto = tempoFogo[ i ];
  if( melhorSaida != -1 && tempoPessoa[ melhorSaida ] > ultimoMinuto ) ultimoMinuto = tempoPessoa[ melhorSaida ];

  int minuto, salaAtual = salaInicial, passoRota = 0, evacuou = 0;
  char enter[ 100 ];
  printf( "\n [Enter] para iniciar a simulacao..." );
  leLinha( enter, sizeof( enter ) );
  for( minuto = 0; minuto <= ultimoMinuto; minuto++ ){
    // salaAtual = ultima sala da rota que a pessoa ja alcancou nesse minuto
    while( tamRota > 0 && passoRota + 1 < tamRota && tempoPessoa[ rota[ passoRota + 1 ] ] <= minuto )
      passoRota++;
    if( tamRota > 0 ) salaAtual = rota[ passoRota ];

    // se ja saiu da sala mas ainda nao chegou na proxima, ela esta no corredor.
    // O ponto no corredor depende de quanto tempo ela ja andou (pessoaSala = -1)
    int pessoaSala = salaAtual, pessoaX = predio->salas[ salaAtual ].x, pessoaY = predio->salas[ salaAtual ].y;
    int proximaSala = -1;
    if( tamRota > 0 && passoRota + 1 < tamRota && minuto > tempoPessoa[ salaAtual ] ){
      proximaSala = rota[ passoRota + 1 ];
      int minutoSaiu = tempoPessoa[ salaAtual ], minutoChega = tempoPessoa[ proximaSala ];
      pessoaX = predio->salas[ salaAtual ].x + ( predio->salas[ proximaSala ].x - predio->salas[ salaAtual ].x ) * ( minuto - minutoSaiu ) / ( minutoChega - minutoSaiu );
      pessoaY = predio->salas[ salaAtual ].y + ( predio->salas[ proximaSala ].y - predio->salas[ salaAtual ].y ) * ( minuto - minutoSaiu ) / ( minutoChega - minutoSaiu );
      pessoaSala = -1;
    }

#ifdef _WIN32
    system( "cls" );
#else
    system( "clear" );
#endif
    printf( "\n === Minuto %d ===\n\n", minuto );
    desenhaPredio( predio, tempoFogo, minuto, pessoaSala, pessoaX, pessoaY, rota, tamRota );
    printf( "\n%s\n", resumo );

    if( tamRota > 0 && salaAtual == melhorSaida && pessoaSala != -1 ){
      printf( "\n Voce chegou na saida %s! Evacuacao concluida.\n", predio->salas[ salaAtual ].nome );
      evacuou = 1;
      break;
    }
    if( pessoaSala == -1 )
      printf( "\n Voce esta no corredor %s -> %s.\n", predio->salas[ salaAtual ].nome, predio->salas[ proximaSala ].nome );
    else
      printf( "\n Voce esta em %s.\n", predio->salas[ salaAtual ].nome );
    if( pessoaSala != -1 && tempoFogo[ salaAtual ] <= minuto ){
      printf( " ATENCAO: voce esta em uma sala em chamas!\n" );
      if( tamRota == 0 ) break;   // nao tem rota e o fogo ja chegou, acaba aqui
    }
    if( modo == 1 ){
      printf( "\n [Enter] para o proximo minuto..." );
      leLinha( enter, sizeof( enter ) );
    } else {
      pausa( 1500 );  // no automatico cada minuto dura 1,5 segundo
    }
  }

  // 5) resultado
  if( evacuou )
    printf( "\n %sDEU CERTO: voce saiu em seguranca pela %s.\033[0m\n", codigoCor( 'v' ), predio->salas[ melhorSaida ].nome );
  else
    printf( "\n %sNAO DEU CERTO: voce nao conseguiu chegar a uma saida.\033[0m\n", codigoCor( 'r' ) );

  // espera o Enter, senao a janela fecha sozinha quando abre pelo .exe
  printf( "\n [Enter] para sair..." );
  leLinha( enter, sizeof( enter ) );

  free( focos ); free( tempoFogo ); free( anteriorFogo );
  free( tempoPessoa ); free( anteriorPessoa ); free( rota );
  liberaGrafo( predio );
  return 0;
}
