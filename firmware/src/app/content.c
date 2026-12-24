/*
 * SPDX-FileCopyrightText: 2026 Fernando Azevedo PU2TQF
 * SPDX-License-Identifier: BSD-3-Clause
 */

/*
 * The letter order follows the CW Academy (CWops) beginner course: A E N T, S I O, R H D L, then the rest. C Q K come
 * early, because CQ is the first thing a beginner wants to hear. Digits come after the letters.
 */
#include "app/content.h"

#include <stddef.h>

const char MEM_CODE content_chars[CONTENT_CHAR_COUNT + 1U] =
    "AENT"
    "SIO"
    "RHDL"
    "CQKU"
    "MWP"
    "FYG"
    "BVJ"
    "XZ"
    "12345"
    "67890"
    "?/.,\002\003\001-";

const content_lesson_t MEM_CODE content_lessons[CONTENT_LESSON_COUNT] = {
    {"A E N T", "A E N T", "AENT", "TEA|EAT|TEN|NET|ANT|ATE|NEAT|TEEN|TAN|TENT"},
    {"S I O", "S I O", "SIO", "NO|IT|IS|SEE|TON|SON|ONE|NOTE|NOISE|STATION|SIT|TOE"},
    {"R H D L", "R H D L", "RHDL", "DE|HR|HI|RED|OLD|HAND|HELLO|RADIO|LAST|ROD|TNR|HEAR"},
    {"C Q K U", "C Q K U", "CQKU", "CQ|CQ CQ|K|TU|QSO|TKS|UR|CALL|QTH|QSL|QRL|CQ DE"},
    {"M W P", "M W P", "MWP", "PWR|HW|PSE|NAME|WPM|OM|OP|MAP|WARM|CW|TEMP|UP"},
    {"F Y G", "F Y G", "FYG", "GM|GA|GE|FER|YL|RIG|FINE|MY|DAY|GUD|FREQ|YAGI"},
    {"B V J", "B V J", "BVJ", "BK|ABT|VY|JOB|BEST|VERT|BEAM|JOHN|JAVA|VIA|BUG|RCVR"},
    {"X Z", "X Z", "XZ", "DX|XYL|EX|ZONE|TX|RX|SIX|XCVR|NEXT|SIZE|ZERO|TAX"},
    {"Numbers 1-5", "Números 1 a 5", "12345", "$|PY2|5W|14|3 EL|52|21|4W|15M|12|DE $|PU5"},
    {"Numbers 6-0", "Números 6 a 0", "67890", "73|599|88|7030|100W|10M|80M|579|28060|2026|TU 73|50"},
    {"Punctuation", "Pontuação", "?/.,\002\003\001-",
     "HW?|QRL?|$/P|$/M|7.030|QRZ?|TU \001|AGN?|73 \001|CALL?|R \003|DE $ \002"},
    {"First contact", "Primeiro contato", NULL,
     "CQ CQ DE $ K|DE $ K|TU 73|QRL?|R R TU|73 TU \001|CQ DX DE $|$ $ K|PSE K|UR CALL?"},
    {"Name and QTH", "Nome e cidade", NULL,
     "NAME IS %|OP %|QTH IS &|QTH BRAZIL|MY NAME HR|NAME? NAME?|UR QTH?|TNX FER CALL|OP? OP?|HR QTH &"},
    {"Q codes", "Código Q", NULL,
     "QRL?|QRZ?|QSL?|QTH?|QRS PSE|QRP 5W|QRM QRM|QSB HR|QSY UP|QRT TU|QRN QSB|QSL VIA LOTW"},
    {"Signal reports", "Reportagem RST", NULL,
     "UR 599|UR 5NN|RST 579|UR RST 559|5NN TU|UR 449 QSB|UR 339 339|R 5NN TU|RST? RST?|599 599 BK"},
    {"Brazilian calls", "Indicativos do Brasil", NULL,
     "$|PY2ABC|PU1XYZ|PP5EG|PT9FD|PR7AR|PY5KD|PS8RF|PU3MN|PV8DX|DE $|ZW5B"},
    {"DX callsigns", "Indicativos DX", NULL, "# DE $|DE #|#|# K|# # K|CQ DE #|TU #|# 5NN|QRZ? DE #|# UR 599"},
    {"Rig and weather", "Equipamento e tempo", NULL,
     "RIG 5W|ANT DIPOLE|ANT VERT|PWR 10W|WX SUNNY|WX RAIN 20C|RIG QRP 5W|ANT YAGI 3 EL|HR WX HOT|ANT EFHW"},
    {"POTA and contest", "POTA e contest", NULL,
     "CQ POTA DE #|CQ TEST #|$ 5NN ^|TU 5NN ^|AGN AGN|NR? NR?|BK TU 73 BK|P2P P2P|CQ SOTA|$/P $/P"},
    {"Full QSO", "QSO completo", NULL,
     "CQ CQ DE $ $ K|# DE $ GM|UR RST 599 599|NAME IS %|QTH @|HW CPY? BK|R R FB OM TU|TNX FER QSO 73|GL ES 73 \001|QSL "
     "VIA LOTW TU"},
};

/* CONTENT_ABBR: the words of real contacts, most used first. */
const content_entry_t MEM_CODE content_abbr[CONTENT_ABBR_COUNT] = {
    {"CQ", "calling anyone", "chamada geral"},
    {"DE", "from, this is", "aqui é"},
    {"K", "go ahead", "câmbio, transmita"},
    {"\004", "only you go ahead", "câmbio, só você"},
    {"TU", "thank you", "obrigado"},
    {"73", "best regards", "abraços"},
    {"BK", "back to you", "de volta a você"},
    {"R", "received", "recebido"},
    {"\001", "end of contact", "fim do contato"},
    {"\002", "end of message", "fim da mensagem"},
    {"\003", "new topic, pause", "novo assunto, pausa"},
    {"\005", "wait", "espere"},
    {"UR", "your, you are", "seu, você está"},
    {"5NN", "599, perfect signal", "599, sinal perfeito"},
    {"RST", "signal report", "reportagem de sinal"},
    {"NAME", "my name is", "meu nome é"},
    {"OP", "operator name", "nome do operador"},
    {"HR", "here", "aqui"},
    {"HW", "how do you copy", "como me copia"},
    {"CPY", "copy", "copiar"},
    {"AGN", "again", "de novo"},
    {"PSE", "please", "por favor"},
    {"TNX", "thanks", "agradecido"},
    {"FER", "for", "por, para"},
    {"ES", "and", "e"},
    {"GM", "good morning", "bom dia"},
    {"GA", "good afternoon", "boa tarde"},
    {"GE", "good evening", "boa noite"},
    {"OM", "old man, friend", "colega, amigo"},
    {"YL", "young lady", "operadora"},
    {"FB", "fine business, great", "muito bom, ótimo"},
    {"DX", "long distance", "longa distância"},
    {"RIG", "station radio", "equipamento, rádio"},
    {"ANT", "antenna", "antena"},
    {"PWR", "power", "potência"},
    {"WX", "weather", "tempo, clima"},
    {"CUL", "see you later", "até mais tarde"},
    {"GL", "good luck", "boa sorte"},
    {"HI", "laughter", "risada"},
    {"88", "love and kisses", "beijos"},
    {"NR", "number", "número"},
    {"SRI", "sorry", "desculpe"},
    {"VY", "very", "muito"},
    {"WID", "with", "com"},
};

const content_entry_t MEM_CODE content_qcodes[CONTENT_QCODE_COUNT] = {
    {"QRL", "frequency in use", "frequência ocupada"},
    {"QRM", "interference", "interferência"},
    {"QRN", "static noise", "ruído atmosférico"},
    {"QRO", "high power", "potência alta"},
    {"QRP", "low power", "potência baixa"},
    {"QRQ", "send faster", "transmita mais rápido"},
    {"QRS", "send slower", "transmita mais devagar"},
    {"QRT", "closing the station", "encerrando a estação"},
    {"QRU", "nothing more for you", "nada mais para você"},
    {"QRV", "ready to receive", "pronto para receber"},
    {"QRX", "stand by", "aguarde"},
    {"QRZ", "who is calling me", "quem me chama"},
    {"QSB", "fading signal", "sinal com desvanecimento"},
    {"QSK", "full break-in", "escuto entre os sinais"},
    {"QSL", "I confirm", "confirmo"},
    {"QSO", "a contact", "contato"},
    {"QSP", "relay a message", "retransmitir mensagem"},
    {"QSY", "change frequency", "mudar de frequência"},
    {"QTH", "my location", "minha localização"},
    {"QTR", "the exact time", "hora certa"},
};

const content_entry_t MEM_CODE content_countries[CONTENT_COUNTRY_COUNT] = {
    {"PU2", "Brazil", "Brasil"},       {"PY2", "Brazil", "Brasil"},
    {"PY5", "Brazil", "Brasil"},       {"PP1", "Brazil", "Brasil"},
    {"PR7", "Brazil", "Brasil"},       {"LU4", "Argentina", "Argentina"},
    {"CE3", "Chile", "Chile"},         {"CX2", "Uruguay", "Uruguai"},
    {"W1", "USA", "Estados Unidos"},   {"K4", "USA", "Estados Unidos"},
    {"N6", "USA", "Estados Unidos"},   {"VE3", "Canada", "Canadá"},
    {"CT1", "Portugal", "Portugal"},   {"EA7", "Spain", "Espanha"},
    {"IK2", "Italy", "Itália"},        {"DL5", "Germany", "Alemanha"},
    {"F6", "France", "França"},        {"G4", "England", "Inglaterra"},
    {"JA1", "Japan", "Japão"},         {"ZL2", "New Zealand", "Nova Zelândia"},
    {"VK3", "Australia", "Austrália"}, {"ZS6", "South Africa", "África do Sul"},
    {"OH2", "Finland", "Finlândia"},   {"SP9", "Poland", "Polônia"},
};

const content_text_t MEM_CODE content_phonetic[26] = {
    "Alfa",    "Bravo", "Charlie", "Delta",  "Echo",     "Foxtrot", "Golf",   "Hotel",  "India",
    "Juliett", "Kilo",  "Lima",    "Mike",   "November", "Oscar",   "Papa",   "Quebec", "Romeo",
    "Sierra",  "Tango", "Uniform", "Victor", "Whiskey",  "X-ray",   "Yankee", "Zulu",
};

/* The most used English words on the air, for whole-word recognition. */
const char MEM_CODE content_words[] =
    "THE|AND|YOU|THAT|WAS|FOR|ARE|WITH|HIS|THEY|THIS|HAVE|FROM|ONE|HAD|WORD|BUT|NOT|WHAT|ALL|WERE|WHEN|YOUR|CAN|SAID|"
    "THERE|USE|EACH|WHICH|SHE|HOW|WILL|OTHER|ABOUT|OUT|MANY|THEN|THEM|SOME|HER|WOULD|MAKE|LIKE|TIME|HAS|LOOK|TWO|MORE|"
    "RADIO|SIGNAL|POWER|WATT|BAND|NOISE|BEAM|WIRE|TOWER|DIPOLE|TUNER|METER|QUIET|STRONG|WEAK|COPY|SOLID|REPORT|"
    "MORNING|EVENING|THANKS|FRIEND|HAPPY|GOOD|LUCK|HOPE|AGAIN|SOON|WORK|HOME|CITY|RAIN|SUNNY|COLD|WARM|WIND";

const content_step_t MEM_CODE content_steps[] = {
    /* Answer a CQ */
    {"CQ CQ DE # # K", "A station calls anyone", "Uma estação chama geral", 0U},
    {"# DE $ $ K", "Answer with your call", "Responda com seu call", 1U},
    {"$ DE # GM UR RST 599 599 NAME BOB K", "Report and name", "Reportagem e nome", 0U},
    {"R UR RST 599 599 NAME % K", "Report and your name", "Reportagem e seu nome", 1U},
    {"R TU % QTH? K", "He asks your QTH", "Ele pergunta seu QTH", 0U},
    {"QTH @ K", "Tell where you are", "Diga onde você está", 1U},
    {"FB TNX QSO 73 DE # \001", "He says goodbye", "Ele se despede", 0U},
    {"TU 73 DE $ \001", "Say goodbye", "Despeça-se", 1U},
    /* Call CQ */
    {"QRL?", "Is the frequency free?", "A frequência está livre?", 1U},
    {"CQ CQ DE $ $ K", "Call anyone", "Chame geral", 1U},
    {"$ DE # # K", "Someone answers!", "Alguém respondeu!", 0U},
    {"# DE $ UR RST 599 599 K", "Greet and report", "Passe a reportagem", 1U},
    {"R TU UR 579 579 NAME ANA K", "Report and name", "Reportagem e nome", 0U},
    {"R TU ANA NAME % 73 \001", "Thank and close", "Agradeça e encerre", 1U},
    {"73 TU E E", "Dit dit: goodbye", "Dit dit: tchau", 0U},
    /* Hunt POTA */
    {"CQ POTA CQ POTA DE # K", "An activator in a park", "Ativador em um parque", 0U},
    {"$", "Send only your call", "Mande só seu call", 1U},
    {"$ GM UR 599 599 BK", "Your report", "Sua reportagem", 0U},
    {"BK R TU UR 599 599 & & BK", "Report and state", "Reportagem e estado", 1U},
    {"BK TU 73 DE # E E", "You are in the log", "Você está no log", 0U},
    {"E E", "Dit dit: goodbye", "Dit dit: tchau", 1U},
    /* Contest */
    {"CQ TEST # #", "A contest call", "Chamada de contest", 0U},
    {"$", "Send only your call", "Mande só seu call", 1U},
    {"$ 5NN 14", "Report and his zone", "Reportagem e zona dele", 0U},
    {"TU 5NN ^", "Report and your CQ zone", "Reportagem e sua zona CQ", 1U},
    {"TU # TEST", "Done, he calls again", "Pronto, ele segue", 0U},
    /* Pileup: many call one rare station */
    {"CQ DX DE # UP", "Rare DX, listens higher", "DX raro, escuta acima", 0U},
    {"$", "Your call, only once", "Seu call, uma vez só", 1U},
    {"$ 5NN", "He picked you!", "Ele escolheu você!", 0U},
    {"R 5NN TU", "Short and quick", "Curto e rápido", 1U},
    {"TU DE # UP", "You are in his log", "Você está no log dele", 0U},
    /* A longer talk: weather, radio, antenna */
    {"$ DE # R FB % HW WX? K", "He asks about the weather", "Ele pergunta do tempo", 0U},
    {"WX SUNNY 28C K", "Tell the weather", "Conte o tempo aí", 1U},
    {"RIG HR 100W ANT YAGI HW? K", "His radio, and yours?", "O rádio dele. E o seu?", 0U},
    {"RIG ~ ANT ! K", "Your radio and antenna", "Seu rádio e antena", 1U},
    {"FB % TNX CHAT 73 GL K", "Thanks and good luck", "Obrigado e boa sorte", 0U},
    {"TNX FER CHAT 73 DE $ \001", "Say goodbye", "Despeça-se", 1U},
};
const uint8_t MEM_CODE content_qso_first[CONTENT_QSO_COUNT + 1U] = {0U, 8U, 15U, 21U, 26U, 31U, 37U};
_Static_assert((sizeof(content_steps) / sizeof(content_steps[0])) == 37U, "content_qso_first must match the steps");

uint8_t content_known_count(uint8_t lesson) {
  static MEM_XDATA uint8_t total;
  const char MEM_CODE* chars;

  total = 0U;
  ++lesson;
  if (lesson > CONTENT_LETTER_LESSONS) {
    lesson = CONTENT_LETTER_LESSONS;
  }
  while (lesson != 0U) {
    --lesson;
    chars = content_lessons[lesson].chars;
    while (*chars != '\0') {
      ++total;
      ++chars;
    }
  }
  return total;
}

uint8_t content_item_count(const char* items) {
  uint8_t count = 1U;
  while (*items != '\0') {
    if (*items == '|') {
      ++count;
    }
    ++items;
  }
  return count;
}

void content_item_copy(const char* items, MEM_XDATA uint8_t index, char MEM_XDATA* MEM_XDATA target) {
  uint8_t length = 0U;
  while (index != 0U) {
    if (*items == '|') {
      --index;
    }
    ++items;
  }
  while ((*items != '\0') && (*items != '|') && (length < CONTENT_TEXT_MAX)) {
    target[length] = *items;
    ++length;
    ++items;
  }
  target[length] = '\0';
}

const content_entry_t MEM_CODE content_world[CONTENT_WORLD_COUNT] = {
    {"GRACIAS", "thanks, in Spanish", "obrigado, em espanhol"},
    {"MERCI", "thanks, in French", "obrigado, em francês"},
    {"DANKE", "thanks, in German", "obrigado, em alemão"},
    {"GRAZIE", "thanks, in Italian", "obrigado, em italiano"},
    {"ARIGATO", "thanks, in Japanese", "obrigado, em japonês"},
    {"SPASIBO", "thanks, in Russian", "obrigado, em russo"},
    {"DZIEKI", "thanks, in Polish", "obrigado, em polonês"},
    {"KIITOS", "thanks, in Finnish", "obrigado, em finlandês"},
    {"TACK", "thanks, in Swedish", "obrigado, em sueco"},
    {"HOLA", "hello, in Spanish", "olá, em espanhol"},
    {"BONJOUR", "good day, in French", "bom dia, em francês"},
    {"HALLO", "hello, in German", "olá, em alemão"},
    {"CIAO", "hi or bye, in Italian", "oi ou tchau, em italiano"},
    {"KONNICHIWA", "good day, in Japanese", "boa tarde, em japonês"},
    {"BOM DIA", "good morning, Portuguese", "bom dia, em português"},
    {"ADIOS", "goodbye, in Spanish", "adeus, em espanhol"},
};

const content_text_t MEM_CODE content_ranks[CONTENT_RANK_COUNT][2] = {
    {"Curious", "Curioso"},    {"Listener", "Ouvinte"},      {"Novice", "Novato"},        {"Learner", "Aprendiz"},
    {"Operator", "Operador"},  {"Steady fist", "Bom punho"}, {"DX hunter", "Caçador DX"}, {"Contester", "Contester"},
    {"Old timer", "Veterano"}, {"CW master", "Mestre CW"},
};

/* The order of GAME_MEDAL_*. */
const content_medal_t MEM_CODE content_medals[CONTENT_MEDAL_COUNT] = {
    {"First step", "Primeiro passo", "See the introduction", "Veja a introdução"},
    {"First lesson", "Primeira aula", "Complete one lesson", "Complete uma aula"},
    {"All sounds", "Todos os sons", "Complete lessons 1 to 11", "Complete as aulas 1 a 11"},
    {"Graduate", "Formado", "Complete all 20 lessons", "Complete as 20 aulas"},
    {"Warm", "Aquecido", "10 right in a row", "10 acertos seguidos"},
    {"On fire", "Pegando fogo", "25 right in a row", "25 acertos seguidos"},
    {"Unstoppable", "Imparável", "50 right in a row", "50 acertos seguidos"},
    {"Perfect", "Perfeito", "A stage with 100%", "Uma etapa com 100%"},
    {"First QSO", "Primeiro QSO", "A QSO with no skips", "Um QSO sem pular nada"},
    {"Good talker", "Bom de papo", "All QSOs with no skips", "Todos os QSOs, sem pular"},
    {"Survivor", "Sobrevivente", "20 points in 3 lives", "20 pontos em 3 vidas"},
    {"Lightning", "Relâmpago", "20 right in 60 seconds", "20 acertos em 60 s"},
    {"Fast ear", "Ouvido rápido", "15 WPM in Speed", "15 PPM em Velocidade"},
    {"Turbo ear", "Ouvido turbo", "25 WPM in Speed", "25 PPM em Velocidade"},
    {"DXer", "DXista", "Work 10 countries", "Trabalhe 10 países"},
    {"Globetrotter", "Volta ao mundo", "Work every country", "Trabalhe todos os países"},
    {"Tireless", "Incansável", "Give 1000 answers", "Dê 1000 respostas"},
    {"Good fist", "Punho de ouro", "Key 100 right answers", "Transmita 100 certas"},
};

/* For a user who never heard Morse. */
const content_intro_t MEM_CODE content_intro[CONTENT_INTRO_COUNT] = {
    {'\0',
     {"What is Morse?", "Letters become sounds.", "It is rhythm, like music."},
     {"O que é Morse?", "Letras viram sons.", "É ritmo, como música."}},
    {'E',
     {"The dit", "A short sound.", "This one is the letter E."},
     {"O ponto (dit)", "Um som curto.", "Sozinho, é a letra E."}},
    {'T',
     {"The dah", "Three times longer.", "This one is the letter T."},
     {"O traço (dah)", "Três vezes mais longo.", "Sozinho, é a letra T."}},
    {'A',
     {"Together", "di-dah is the letter A.", "Hear one sound, not two."},
     {"Juntos", "di-dah é a letra A.", "Ouça um som só, não dois."}},
    {'K',
     {"Do not count", "Learn the whole sound,", "never count the dits."},
     {"Não conte pontos", "Decore o som inteiro,", "nunca conte os pontos."}},
    {'\0',
     {"Your lessons", "Meet, recognize, send,", "then read real words."},
     {"As suas aulas", "Conheça, reconheça,", "transmita e leia."}},
    {'\0',
     {"Mistakes help", "What you miss comes back", "more often, until it fits"},
     {"Errar ajuda", "O que você erra volta", "mais vezes, até fixar."}},
    {'\0',
     {"A little, often", "10 minutes each day beat", "two hours on Sunday. 73!"},
     {"Pouco e sempre", "10 minutos por dia valem", "mais que 2 h no domingo."}},
};
