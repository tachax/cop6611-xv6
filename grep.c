// Simple grep.  Only supports ^ . * $ operators.

#include "types.h"
#include "stat.h"
#include "user.h"

char buf[1024];
char lowercaseLine[1024]; 
int match(char*, char*);

char toLowerChar(char letter) {
  if (letter >= 'A' && letter <= 'Z') {
    return letter + ('a' - 'A');
  }
  return letter;
}

void toLowerString(char *destination, char *source) {
  int charIndex = 0;
  while (source[charIndex] != '\0') {
    destination[charIndex] = toLowerChar(source[charIndex]);
    charIndex++;
  }
  destination[charIndex] = '\0';
}

void
grep(char *pattern, int fd, int caseInsensitive, int showLineNumbers, int invertMatch)
{
  int n, m;
  char *p, *q;
  int lineNumber = 0;

  m = 0;
  while((n = read(fd, buf+m, sizeof(buf)-m-1)) > 0){
    m += n;
    buf[m] = '\0';
    p = buf;
    while((q = strchr(p, '\n')) != 0){
      *q = 0;
      lineNumber++;

      char *lineToMatch = p;
      if (caseInsensitive) {
        toLowerString(lowercaseLine, p);
        lineToMatch = lowercaseLine;
      }
      int lineMatches = match(pattern, lineToMatch);

      if (invertMatch == 1) {
        if (lineMatches == 1) {
          lineMatches = 0;
        } else {
          lineMatches = 1;
        }
      }

      if (lineMatches == 1) {
        *q = '\n';
        if (showLineNumbers) {
          printf(1, "%d:", lineNumber);
        }
        write(1, p, q+1 - p);
      }
      p = q+1;
    }
    if(p == buf)
      m = 0;
    if(m > 0){
      m -= p - buf;
      memmove(buf, p, m);
    }
  }
}

int
main(int argc, char *argv[])
{
  int fd, i;
  char *pattern = 0;
  int caseInsensitive = 0; // -i
  int showLineNumbers = 0; // -n
  int invertMatch = 0; // -v
  int firstFileIndex = argc;

  for (int argIndex = 1; argIndex < argc; argIndex++) {
    if (argv[argIndex][0] == '-') {
      for (int charIndex = 1; argv[argIndex][charIndex] != '\0'; charIndex++) {
        char flagLetter = argv[argIndex][charIndex];
        if (flagLetter == 'i') {
          caseInsensitive = 1;
        } else if (flagLetter == 'n') {
          showLineNumbers = 1;
        } else if (flagLetter == 'v') {
          invertMatch = 1;
        } else {
          printf(2, "grep: invalid option -%c\n", flagLetter);
          exit();
        }
      }
    } else {
      pattern = argv[argIndex];
      firstFileIndex = argIndex + 1;
      break;
    }
  }

  if (pattern == 0) {
    printf(2, "usage: grep [-inv] pattern [file ...]\n");
    exit();
  }

  if (caseInsensitive) {
    toLowerString(pattern, pattern);
  }

  if (firstFileIndex >= argc) {
    grep(pattern, 0, caseInsensitive, showLineNumbers, invertMatch);
    exit();
  }

  for(i = firstFileIndex; i < argc; i++){
    if((fd = open(argv[i], 0)) < 0){
      printf(1, "grep: cannot open %s\n", argv[i]);
      exit();
    }
    grep(pattern, fd, caseInsensitive, showLineNumbers, invertMatch);
    close(fd);
  }
  exit();
}

// Regexp matcher from Kernighan & Pike,
// The Practice of Programming, Chapter 9.

int matchhere(char*, char*);
int matchstar(int, char*, char*);

int
match(char *re, char *text)
{
  if(re[0] == '^')
    return matchhere(re+1, text);
  do{  // must look at empty string
    if(matchhere(re, text))
      return 1;
  }while(*text++ != '\0');
  return 0;
}

// matchhere: search for re at beginning of text
int matchhere(char *re, char *text)
{
  if(re[0] == '\0')
    return 1;
  if(re[1] == '*')
    return matchstar(re[0], re+2, text);
  if(re[0] == '$' && re[1] == '\0')
    return *text == '\0';
  if(*text!='\0' && (re[0]=='.' || re[0]==*text))
    return matchhere(re+1, text+1);
  return 0;
}

// matchstar: search for c*re at beginning of text
int matchstar(int c, char *re, char *text)
{
  do{  // a * matches zero or more instances
    if(matchhere(re, text))
      return 1;
  }while(*text!='\0' && (*text++==c || c=='.'));
  return 0;
}

