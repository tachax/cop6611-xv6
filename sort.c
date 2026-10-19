#include "types.h"
#include "stat.h"
#include "user.h"

#define MAX_BUFFER_SIZE 32768
#define MAX_LINE_COUNT  2048   

char fileBuffer[MAX_BUFFER_SIZE];   
char *lineArray[MAX_LINE_COUNT];    

// number at the start of a line, like sort -n: skips leading spaces,
// allows a '-' sign, and gives 0 if the line doesn't start with a number
int leadingNumber(char *line) {
  while (*line == ' ' || *line == '\t') {
    line++;
  }
  int isNegative = 0;
  if (*line == '-') {
    isNegative = 1;
    line++;
  }
  int number = 0;
  while (*line >= '0' && *line <= '9') {
    number = number * 10 + (*line - '0');
    line++;
  }
  if (isNegative) {
    number = -number;
  }
  return number;
}

void insertionSort(char *lines[], int lineCount, int reverse, int numeric) {
  for (int currentIndex = 1; currentIndex < lineCount; currentIndex++) {
    char *currentLine = lines[currentIndex];
    int compareIndex = currentIndex - 1;

    while (compareIndex >= 0) {
      int comparisonResult = 0;
      if (numeric) {
        int previousNumber = leadingNumber(lines[compareIndex]);
        int currentNumber = leadingNumber(currentLine);
        if (previousNumber > currentNumber) {
          comparisonResult = 1;
        } else if (previousNumber < currentNumber) {
          comparisonResult = -1;
        }
      }
      
      if (comparisonResult == 0) {
        comparisonResult = strcmp(lines[compareIndex], currentLine);
      }
      if (reverse) {
        comparisonResult = -comparisonResult;
      }
      
      if (comparisonResult <= 0) {
        break;
      }
      lines[compareIndex + 1] = lines[compareIndex];
      compareIndex = compareIndex - 1;
    }

    lines[compareIndex + 1] = currentLine;
  }
}

void printLines(char *lines[], int lineCount, int unique) {
  for (int lineIndex = 0; lineIndex < lineCount; lineIndex++) {
    if (unique && lineIndex > 0 && strcmp(lines[lineIndex], lines[lineIndex - 1]) == 0) {
      continue;
    }
    printf(1, "%s\n", lines[lineIndex]);
  }
}

int main(int argc, char *argv[]) {
  int fileDescriptor = -1;
  char *flag = 0;

  for (int argIndex = 1; argIndex < argc; argIndex++) {
    if (argv[argIndex][0] == '-') {
      flag = argv[argIndex];
    } else {
      if ((fileDescriptor = open(argv[argIndex], 0)) < 0) {
        printf(2, "sort: cannot open %s\n", argv[argIndex]);
        exit();
      }
    }
  }

  // no filename given (e.g. cat file | sort): read from standard input
  if (fileDescriptor < 0) {
    fileDescriptor = 0;
  }

  int reverse = 0;
  if (flag != 0 && strcmp(flag, "-r") == 0) {
    reverse = 1;
  }

  int numeric = 0;
  if (flag != 0 && strcmp(flag, "-n") == 0) {
    numeric = 1;
  }

  int unique = 0;
  if (flag != 0 && strcmp(flag, "-u") == 0) {
    unique = 1;
  }

  int totalBytesRead = 0;
  int bytesRead;
  while ((bytesRead = read(fileDescriptor, fileBuffer + totalBytesRead, MAX_BUFFER_SIZE - 1 - totalBytesRead)) > 0) {
    totalBytesRead += bytesRead;
  }
  if (fileDescriptor != 0) {
    close(fileDescriptor);
  }
  fileBuffer[totalBytesRead] = '\0';

  int lineCount = 0;
  int lineStart = 0;
  for (int charIndex = 0; charIndex < totalBytesRead; charIndex++) {
    if (fileBuffer[charIndex] == '\n') {
      fileBuffer[charIndex] = '\0';
      if (lineCount < MAX_LINE_COUNT) {
        lineArray[lineCount++] = fileBuffer + lineStart;
      }
      lineStart = charIndex + 1;
    }
  }

  if (lineStart < totalBytesRead && lineCount < MAX_LINE_COUNT) {
    lineArray[lineCount++] = fileBuffer + lineStart;
  }

  insertionSort(lineArray, lineCount, reverse, numeric);
  printLines(lineArray, lineCount, unique);

  exit();
}
