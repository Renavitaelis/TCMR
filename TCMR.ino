//Pré inicializando o LCD I2C 16x2:
#include <Wire.h> // Biblioteca utilizada para fazer a comunicação com o I2C
#include <LiquidCrystal_I2C.h> // Biblioteca utilizada para fazer a comunicação com o display 16x2 

#define col 16 // Serve para definir o numero de colunas do display utilizado
#define lin  2 // Serve para definir o numero de linhas do display utilizado
#define ende  0x27 // Serve para definir o endereço do display.

LiquidCrystal_I2C lcd(ende,col,lin); // Chamada da função LiquidCrystal para ser usada com o I2C

//Variáveis necessárias para o funcionamento do tradutor:
static char mensagem[(5*col)]; // char que vai armazenar todos os pontos traços e barras em sequencia
static char traducao[col]; // char que vai armazenar todas as letras traduzidas
static uint8_t pos = 0; // Posição no index do array de chars mensagem
static uint8_t letras = 0; // Posição no index do array de chars traducao
static uint8_t tamanhoLetra = 0; // Usada para diferenciação entre letras
static bool inicializado = false; // Usada na inicialização do contador

/*
  '.', // E
  '-',  // T

  '.', '.', // I
  '.', '-', // A

  '-', '.', // N
  '-', '-',  // M

  '.','.','.' // S
  '.','.','-', // U

  '.','-','.', // R
  '.','-','-', // W

  '-','.','.', // D
  '-','.','-', // K

  '-','-','.', // G
  '-','-','-',  // O

  '.','.','.','.', // H
  '.','.','.','-', // V

  '.','.','-','.', // F
  '.','.','-','-', // . (Não Definido Oficialmente)

  '.','-','.','.', // L
  '.','-','.','-', // ? (Não Definido Oficialmente)

  '.','-','-','.', // P
  '.','-','-','-', // J

  '-','.','.','.', // B
  '-','.','.','-', // X

  '-','.','-','.', // C
  '-','.','-','-', // Y

  '-','-','.','.', // Z
  '-','-','.','-', // Q

  '-','-','-','.', // ! (Não Definido Oficialmente)
  '-','-','-','-',  // , (Não Definido Oficialmente)
*/

static const char Letras30[30] =
{ //Começam com '.'                   Começam com '-'
  'E',                                'T',
  'I','A',                            'N','M',
  'S','U','R','W',                    'D','K','G','O',
  'H','V','F','.','L','?','P','J',    'B','X','C','Y','Z','Q','!',','
};

//Funções:

//Inicializando o Arduino:
void setup() {

  // Pinos Digitais :
  pinMode(0, OUTPUT); // Envia pulsos p/ clock do contador unidades (Direita)
  pinMode(1, OUTPUT); // Reseta ambos os contadores
  pinMode(2, OUTPUT); // LEDs (Juntos)
  //Caso queira é possivel aumentar a diferenciação de inputs e usar mais portas, caso opte por fazer isso, recomenda-se mais 2 saidas digitais além da saida 2)

  //Pinos Analógicos : (Botões + LCD I2C)
  pinMode(A0, INPUT_PULLUP); // Limpa e Reseta LCD I2C e o tradutor
  pinMode(A1, INPUT_PULLUP); // Termina uma letra ou adiciona espaço ( | )
  pinMode(A2, INPUT_PULLUP); // Traço ( - )
  pinMode(A3, INPUT_PULLUP); // Ponto ( . )
  // pinMode(A4, SDA - LCD I2C)
  // PinMode(A5, SDL - LCD I2C)

  //Inicializa o LCD I2C:
  lcd.init(); // Serve para iniciar a comunicação com o display já conectado
  lcd.backlight(); // Serve para ligar a luz do display
  lcd.clear(); // Serve para limpar a tela do display
}

void digitalPulse(uint8_t Entrada, uint8_t DelayDPulso)
{
  digitalWrite(Entrada, HIGH);
  if (DelayDPulso) delay(DelayDPulso);
  digitalWrite(Entrada, LOW);
}

void LimparLinha(uint8_t linha)
{
  lcd.setCursor(0, linha);
	for (uint8_t limpeza = 0; limpeza < col ; limpeza++) lcd.print(' ');
  lcd.setCursor(0, linha);
}

void ResetarContador() {digitalPulse(1,0);}

void ResetarTradutor(bool resetarContador)
{
  lcd.clear();
  pos = 0; letras = 0; tamanhoLetra = 0;
  inicializado = false;
  for (uint8_t limpeza = 0; limpeza < sizeof(mensagem); limpeza++)
    {
      mensagem[limpeza] = '\0';
      if(limpeza < col) traducao[limpeza] = '\0';
    }
  if(resetarContador) ResetarContador();
}

void PulsarContador(bool estado)
{
  if (!estado) // Zera o contador para garantir que a contagem seja correta
  {
    ResetarContador();
    inicializado = true; // Devida à mensagem de inicialização, não se pode colocar essa parte dentro de ResetarContador()
  }

  // Envia um pulso ao clock do contador
  digitalPulse(0,0);
}

void PulsarLED(char tipo)
{
  switch (tipo)
  {
    case '.': digitalPulse(2,500); break;
    case '-': digitalPulse(2,1000); break;
    case ' ': delay(500); break;
    default: break;
  }
  delay(250);
}

void EscreverMorse(char botao)
{
  delay(250); // Impede de acidentalmente pressionar múltiplas vezes o mesmo botão

  if (!inicializado) lcd.clear();

  if (botao != '_')
  {
    tamanhoLetra = (botao != '|')? (tamanhoLetra+1) : tamanhoLetra;
      
    lcd.setCursor(pos%col, 0);
    mensagem[pos] = botao;
    lcd.print(mensagem[pos]);
    
    PulsarLED(botao);
    PulsarContador(inicializado);
    
    pos++;

    if (botao == '|')
    {
      traducao[letras] = TraduzirMorsePLetra(tamanhoLetra);
      lcd.setCursor(letras, 1);
      lcd.print(traducao[letras]);
      tamanhoLetra = 0;
      letras++;
    }
  }

  else
  {
    if(letras)
    {
      traducao[letras] = ' ';
      lcd.setCursor(letras, 1);
      lcd.print(traducao[letras]);
      lcd.setCursor(letras, 1);
      lcd.print('<');
      letras--;

      if(pos%col >= (col-4)) // Não cabe mais um input na primeira linha, então limpa-se apenas ela
      {
        LimparLinha(0);
        pos = 0;
      }
    }

  }

  if(tamanhoLetra == 4) EscreverMorse('|'); // Como não há outputs com 5+ entradas, para evitar problemas de tradução, "apertamos" o botão "A1"
  
  if (letras == col) TraduzirLetraPMorse(); // Chegamos ao fim da linha
}

char TraduzirMorsePLetra(uint8_t letraTamanho)
{
  if (!letraTamanho) return ' ';

  uint8_t primeiroSimbolo = pos % col - letraTamanho - 1;
  uint8_t indice = 0;

  for (uint8_t VerificaTraco = 0; VerificaTraco < letraTamanho; VerificaTraco++)
  {
    indice <<= 1;

    if (mensagem[primeiroSimbolo + VerificaTraco] == '-') indice |= 1;
  }

  return Letras30[((1 << letraTamanho) - 2) + indice];
}

void TraduzirLetraPMorse()
{
  for (uint8_t let = 0, simb = (pos%col-tamanhoLetra-1); let < letras; let++)
  {
    LimparLinha(0);
    lcd. print ("Traduzindo: '");
    lcd. print (traducao[let]);
    lcd. print (" '");
    delay(500); // Garante uma melhor visualização

    while (mensagem[simb] != '|') PulsarLED(mensagem[simb++]);

    simb++;
  }
  
  //Como chegamos ao final da tela, "apertamos" uma versão modificada de "A0" (Sem resetar o contador);
  ResetarTradutor(false);
}

//Loop Principal
void loop()
{
  //Mensagem Inicialização (antes do primeiro input)
  if (!inicializado)
  {
    lcd.setCursor(0,0);
    lcd.print(" Tradutor Morse");
    lcd.setCursor(0,1);
    lcd.print("Feito Por Roger");
  }
  //Botões:
  if (digitalRead(A0) == LOW) //Limpar/Resetar ou Apagar letra anterior
    if (!letras) ResetarTradutor(true);
    else EscreverMorse('_');

  if (digitalRead(A1) == LOW) EscreverMorse('|');//Próxima Letra ou espaço

  if (digitalRead(A2) == LOW) EscreverMorse('-');//Traço

  if (digitalRead(A3) == LOW) EscreverMorse('.');//Ponto
}
