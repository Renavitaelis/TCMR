//Pré inicializando o LCD I2C 16x2:
#include <Wire.h> // Biblioteca utilizada para fazer a comunicação com o I2C
#include <LiquidCrystal_I2C.h> // Biblioteca utilizada para fazer a comunicação com o display 16x2 

#define col 16 // Serve para definir o numero de colunas do display utilizado
#define lin  2 // Serve para definir o numero de linhas do display utilizado
#define ende  0x27 // Serve para definir o endereço do display.

LiquidCrystal_I2C lcd(ende,col,lin); // Chamada da função LiquidCrystal para ser usada com o I2C

//Variáveis necessárias para o funcionamento do tradutor:
static char mensagem[15]; // char que vai armazenar todos os pontos traços e barras em sequencia
static char traducao[15]; // char que vai armazenar todas as letras traduzidas
static int pos = 0; // Posição no index do array de chars mensagem
static int letras = 0; // Posição no index do array de chars traducao
static int tamanhoLetra = 0; // Usada para diferenciação entre letras
static bool inicializado = false; // Usada na inicialização do contador

//Funções:

//Inicializando o Arduino:
void setup() {

  // Pinos Digitais :
  pinMode(0, OUTPUT); // Envia pulsos p/ clock do contador unidades (Direita)
  pinMode(1, OUTPUT); // Reseta ambos os contadores
  pinMode(2, OUTPUT); // LEDs (Juntos)
  //Caso queira é possivel aumentar a diferenciação de inputs e usar mais portas, caso opte por fazer isso, recomenda-se mais 2 saidas digitais além da saida 2)

  //Pinos Analógicos : (Botões + LCD I2C)
  pinMode(A0, INPUT); // Limpa e Reseta LCD I2C e o tradutor
  pinMode(A1, INPUT); // Termina uma letra ou adiciona espaço ( | )
  pinMode(A2, INPUT); // Traço ( - )
  pinMode(A3, INPUT); // Ponto ( . )
  // pinMode(A4, SDA - LCD I2C)
  // PinMode(A5, SDL - LCD I2C)

  //Inicializa o LCD I2C:
  lcd.init(); // Serve para iniciar a comunicação com o display já conectado
  lcd.backlight(); // Serve para ligar a luz do display
  lcd.clear(); // Serve para limpar a tela do display
}

void LimparLinha(int linha)
{
  lcd.setCursor(0, linha);
	for (int limpeza = 0; limpeza < 16 ; limpeza++)
    lcd.print(' ');
}

void ResetarTradutor(bool resetarContador)
{
  lcd.clear();
  pos = 0;
  letras = 0;
  tamanhoLetra = 0;
  inicializado = false;
  for (int limpeza = 0; limpeza < 16; limpeza++)
    {
      mensagem[limpeza] = '\0';
      traducao[limpeza] = '\0';
    }
  if (resetarContador ==  true)
    ResetarContador();
}

void ResetarContador()
{
  digitalWrite(1, HIGH);
  digitalWrite(1, LOW);
}

void PulsarContador(bool estado)
{
  if (estado == false) // Zera o contador para garantir que a contagem esteja correta
  {
    ResetarContador();
    inicializado = true; // Devida à mensagem de inicialização, não se pode colocar essa parte dentro de ResetarContador()
  }

  // Envia um pulso ao clock do contador
  digitalWrite(0, HIGH);
  digitalWrite(0, LOW);
}

void PulsarLED(char tipo)
{
  switch (tipo)
  {
    case '.':
      digitalWrite(2,HIGH);
      delay(500);
      digitalWrite(2,LOW);
      break;
    case '-':
      digitalWrite(2,HIGH);
      delay(1000);
      digitalWrite(2,LOW);
      break;
    case ' ':
      delay(500);
      break;
  }  
}


void EscreverMorse(char botao)
{
  delay(250); // Impede de acidentalmente pressionar múltiplas vezes o mesmo botão

  if (inicializado == false)
    lcd.clear();

  switch (botao)
  {
    case '.':
      tamanhoLetra++;
      
      lcd.setCursor(pos%16, 0);
      mensagem[pos] = botao;
      lcd.print(mensagem[pos]);
      
      PulsarLED(botao);
      PulsarContador(inicializado);
      
      pos++;
      
      break;
    case '-':
      tamanhoLetra++;
      
      lcd.setCursor(pos%16, 0);
      mensagem[pos] = botao;
      lcd.print(mensagem[pos]);

      PulsarLED(botao);
      PulsarContador(inicializado);
      
      pos++;
      
      break;
    case '|':
      lcd.setCursor(pos%16, 0);
      mensagem[pos] = botao;
      lcd.print(mensagem[pos]);
      
      pos++;
      
      PulsarContador(inicializado);
      
      traducao[letras] = TraduzirMorsePLetra(tamanhoLetra);
      lcd.setCursor(letras, 1);
      lcd.print(traducao[letras]);
      tamanhoLetra = 0;
      letras++;

      if(pos%16 >= 12) // Não cabe mais um input na primeira linha, então limpa-se apenas ela
      {
        LimparLinha(0);
        pos = 0;
      }
      
      break;
    case '_':
      if (letras > 0)
      {
        traducao[letras] = ' ';
        lcd.setCursor(letras, 1);
        lcd.print(traducao[letras]);
        lcd.setCursor(letras, 1);
        lcd.print('<');
        letras--;
      }
      break;
  }

  if(tamanhoLetra == 4) // Como não há outputs com 5+ entradas, para evitar problemas de tradução, "apertamos" o botão "A1"
    EscreverMorse('|');
  
  if (letras == 16) // Chegamos ao fim da segunda linha do display
    TraduzirLetraPMorse();
}

char TraduzirMorsePLetra(int tl)
{
  //O switch está ordenado em função da qtde de inputs necessários para escrever uma letra, não em ordem alfabética
  switch (tl)
  {
    case 0:
      return ' ';
      break;
    
    case 1:
      if(mensagem[pos%16-tl-1] == '.')
    	  return 'E';
      else
    	  return 'T';
      break;
    
    case 2:
      if(mensagem[pos%16-tl-1] == '.') // . ()
        if(mensagem[pos%16-tl] == '.') // . .
          return 'I';
        else// . -
          return 'A';
      else // - ()
        if(mensagem[pos%16-tl] == '-') // - -
          return 'M';
        else// - .
          return 'N';
      break;
    
    case 3:
    	if(mensagem[pos%16-tl-1] == '.') // . () ()
    		if(mensagem[pos%16-tl] == '.') // . . ()
    			if(mensagem[pos%16-tl+1] == '.') // . . .
    				return 'S';
    			else // . . -
    				return 'U';
    		else // . - ()
    			if(mensagem[pos%16-tl+1] == '.') // . - .
    				return 'R';
    			else // . - -
    				return 'W';
    	
    	else // - () ()
    		if(mensagem[pos%16-tl] == '-') // - - ()
    			if(mensagem[pos%16-tl+1] == '-') // - - -
    				return 'O';
    			else // - - .
    				return 'G';
    		else // - . ()
    			if(mensagem[pos%16-tl+1] == '-') // - . -
    				return 'K';
    			else // - . .
    				return 'D';
      break;
    
    case 4:
    	if(mensagem[pos%16-tl-1] == '.') // . () () ()
    		if(mensagem[pos%16-tl] == '.') // . . () ()
    			if(mensagem[pos%16-tl+1] == '.') // . . . ()
    				if(mensagem[pos%16-tl+2] == '.') // . . . .
    					return 'H';
    				else // . . . -
    					return 'V';
    			else // . . - ()
    				if(mensagem[pos%16-tl+2] == '.') // . . - .
    					return 'F';
    				else // . . - -
    					return '.'; // Não definido oficialmente
    		else // . - () ()
    			if(mensagem[pos%16-tl+1] == '.') // . - . ()
    				if(mensagem[pos%16-tl+2] == '.') // . - . .
    					return 'L';
    				else // . - . -
    					return '?'; // Não definido oficialmente
    			else // . - - ()
    				if(mensagem[pos%16-tl+2] == '.') // . - - .
    					return 'P';
    				else // . - - -
    					return 'J';
    	
    	else // - () () ()
    		if(mensagem[pos%16-tl] == '-') // - - () ()
    			if(mensagem[pos%16-tl+1] == '-') // - - - ()
    				if(mensagem[pos%16-tl+2] == '-') // - - - -
    					return ','; // Não definido oficialmente
    				else // - - - .
    					return '!'; // Não definido oficialmente
    			else // - - . ()
    				if(mensagem[pos%16-tl+2] == '-') // - - . -
    					return 'Q';
    				else // - - . .
    					return 'Z';
    		else // - . () ()
    			if(mensagem[pos%16-tl+1] == '-') // - . - ()
    				if(mensagem[pos%16-tl+2] == '-') // - . - -
    					return 'Y';
    				else // - . - .
    					return 'C';
    			else // - . . ()
    				if(mensagem[pos%16-tl+2] == '-') // - . . -
    					return 'X';
    				else // - . . .
    					return 'B';
      break;
  }
}

void TraduzirLetraPMorse()
{
  for (int l = 0; l < 16 ; l++)
    {
      LimparLinha(0);
      lcd.setCursor(0, 0);
      lcd. print ("Traduzindo: '");
      lcd.setCursor(13, 0);
      lcd. print (traducao[l]);
      lcd. print ("'");
      delay(500); // Garante uma melhor visualização
      
      //O switch está ordenado em função da qtde de inputs necessários para escrever uma letra, não em ordem alfabética
      switch (traducao[l])
      {
        // 1 Input/Pulso:
        case ' ':
          PulsarLED(' ');
          break;
        case 'E':
          PulsarLED('.');
          break;
        case 'T':
          PulsarLED('-');
          break;

        // 2 Inputs/Pulsos:
        case 'I':
          PulsarLED('.');
          delay(250);
          PulsarLED('.');
          break;
        case 'A':
          PulsarLED('.');
          delay(250);
          PulsarLED('-');
          break;
        case 'M':
          PulsarLED('-');
          delay(250);
          PulsarLED('-');
          break;
        case 'N':
          PulsarLED('-');
          delay(250);
          PulsarLED('.');
          break;

        // 3 Inputs/Pulsos:
        case 'S':
          PulsarLED('.');
          delay(250);
          PulsarLED('.');
          delay(250);
          PulsarLED('.');
          break;
        case 'U':
          PulsarLED('.');
          delay(250);
          PulsarLED('.');
          delay(250);
          PulsarLED('-');
          break;
        case 'R':
          PulsarLED('.');
          delay(250);
          PulsarLED('-');
          delay(250);
          PulsarLED('.');
          break;
        case 'W':
          PulsarLED('.');
          delay(250);
          PulsarLED('-');
          delay(250);
          PulsarLED('-');
          break;
        case 'O':
          PulsarLED('-');
          delay(250);
          PulsarLED('-');
          delay(250);
          PulsarLED('-');
          break;
        case 'G':
          PulsarLED('-');
          delay(250);
          PulsarLED('-');
          delay(250);
          PulsarLED('.');
          break;
        case 'K':
          PulsarLED('-');
          delay(250);
          PulsarLED('.');
          delay(250);
          PulsarLED('-');
          break;
        case 'D':
          PulsarLED('-');
          delay(250);
          PulsarLED('.');
          delay(250);
          PulsarLED('.');
          break;

        // 4 Inputs/Pulsos:
        case 'H':
          PulsarLED('.');
          delay(250);
          PulsarLED('.');
          delay(250);
          PulsarLED('.');
          delay(250);
          PulsarLED('.');
          break;
        case 'V':
          PulsarLED('.');
          delay(250);
          PulsarLED('.');
          delay(250);
          PulsarLED('.');
          delay(250);
          PulsarLED('-');
          break;
        case 'F':
          PulsarLED('.');
          delay(250);
          PulsarLED('.');
          delay(250);
          PulsarLED('-');
          delay(250);
          PulsarLED('.');
          break;
        case 'L':
          PulsarLED('.');
          delay(250);
          PulsarLED('-');
          delay(250);
          PulsarLED('.');
          delay(250);
          PulsarLED('.');
          break;
        case 'P':
          PulsarLED('.');
          delay(250);
          PulsarLED('-');
          delay(250);
          PulsarLED('-');
          delay(250);
          PulsarLED('.');
          break;
        case 'J':
          PulsarLED('.');
          delay(250);
          PulsarLED('-');
          delay(250);
          PulsarLED('-');
          delay(250);
          PulsarLED('-');
          break;
        case 'Q':
          PulsarLED('-');
          delay(250);
          PulsarLED('-');
          delay(250);
          PulsarLED('.');
          delay(250);
          PulsarLED('-');
          break;
        case 'Z':
          PulsarLED('-');
          delay(250);
          PulsarLED('-');
          delay(250);
          PulsarLED('.');
          delay(250);
          PulsarLED('.');
          break;
        case 'Y':
          PulsarLED('-');
          delay(250);
          PulsarLED('.');
          delay(250);
          PulsarLED('-');
          delay(250);
          PulsarLED('-');
          break;
        case 'C':
          PulsarLED('-');
          delay(250);
          PulsarLED('.');
          delay(250);
          PulsarLED('-');
          delay(250);
          PulsarLED('.');
          break;
        case 'X':
          PulsarLED('-');
          delay(250);
          PulsarLED('.');
          delay(250);
          PulsarLED('.');
          delay(250);
          PulsarLED('-');
          break;
        case 'B':
          PulsarLED('.');
          delay(250);
          PulsarLED('.');
          delay(250);
          PulsarLED('.');
          delay(250);
          PulsarLED('.');
          break;

        // 4 Inputs Especiais (Pontuação):
        case '.': // Não definido oficialmente
          PulsarLED('.');
          delay(250);
          PulsarLED('.');
          delay(250);
          PulsarLED('-');
          delay(250);
          PulsarLED('-');
          break;
        case ',': // Não definido oficialmente
          PulsarLED('-');
          delay(250);
          PulsarLED('-');
          delay(250);
          PulsarLED('-');
          delay(250);
          PulsarLED('-');
          break;
        case '?': // Não definido oficialmente
          PulsarLED('.');
          delay(250);
          PulsarLED('-');
          delay(250);
          PulsarLED('.');
          delay(250);
          PulsarLED('-');
          break;
        case '!': // Não definido oficialmente
          PulsarLED('-');
          delay(250);
          PulsarLED('-');
          delay(250);
          PulsarLED('-');
          delay(250);
          PulsarLED('.');
          break;
      }
    }
  
  //Como chegamos ao final da tela, "apertamos" uma versão modificada de "A0" (Sem resetar o contador);
  ResetarTradutor(false);
}

//Loop Principal
void loop()
{
  //Mensagem Inicialização (antes do primeiro input)
  if (inicializado == false)
  {
    lcd.setCursor(0,0);
    lcd.print(" Tradutor Morse");
    lcd.setCursor(0,1);
    lcd.print("Feito Por: Roger");
  }
  //Botões:
  if (analogRead(A0) > 100) //Limpar/Resetar ou Apagar letra anterior
    if (letras == 0)
      ResetarTradutor(true);
    else
      EscreverMorse('_');

  if (analogRead(A1) > 900) //Próxima Letra ou espaço
    EscreverMorse('|');

  if (analogRead(A2) > 100) //Traço
    EscreverMorse('-');

  if (analogRead(A3) > 100) //Ponto
    EscreverMorse('.');
}
