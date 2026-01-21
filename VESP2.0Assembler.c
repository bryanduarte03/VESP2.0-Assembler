/*
Name:Bryan M Duarte
Class:ENEE350
Section:0101
Program: VESP2.0 Assembler

This program takes in a VESP assembly files and assembles a file that can run on the VESP2.0 machine.
It uses a 2 pass algorithm which creates a labeltable and then encodes instructions to the output.vesp file.

HOW TO COMPILE!!!!!
This code works on windows,macOS, and Linux. The code was developed on Linux and was tested using the Linux compiler for C.

To compile for your operating system:

	
Windows (MinGW)
gcc -std=c11 -Wall -Wextra -Wpedantic VESP2.0Assembler.c -o VESP2.0Assembler.exe

Windows(MSVC)
gcc -std=c11 -Wall -Wextra -Wpedantic VESP2.0Assembler.c -o VESP2.0Assembler.exe

macOS
clang -std=c11 -Wall -Wextra -Wpedantic VESP2.0Assembler.c -o VESP2.0Assembler

Linux 
gcc -std=c11 -Wall -Wextra -Wpedantic -g VESP2.0Assembler.c -o VESP2.0Assembler

How to Test Code Output
Now that we’ve compiled lets run the program. To run the program on Linux, I entered
./VESP2.0Assembler test1.asm (Linux or macOS)

For Windows you may use .\VESP2.0Assembler.exe test1.asm   (for powershell) or     
 VESP2.0Assembler.exe test1.asm     (for command prompt)


Because I am on Linux I have not been able to execute the application
but for linux and macOS I am confident thats the right command.


*/

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <stdint.h>
#include <errno.h>

typedef struct{
      char name[32];
      uint16_t address; //LabelTable data structure holds a label name and memory location
} Label;

//LabelTable holds a large array of label mappings of memory locations.
typedef struct {
      Label table[100];
      int count;
} LabelTable;

int decode_opcode(const char *opcode, uint16_t *out);
int word_count(const char *opcode);
int reg_code(const char *s, uint16_t *result);
int string_tohex(const char *s, uint16_t *result);
int lookuplabel(const LabelTable *t, const char *name, uint16_t *out_addr);
int is_empty(const char *line);
int tokenizeline(char *line, char *opcode, char *operand1, char *operand2);
void processline(char *line);

//intialized a LabelTable by setting count to 0.
void tableinit(LabelTable *table){
      table->count = 0;
}

//checks if a line is empty.
int is_empty(const char *line){
      if(!line){
         return 1;
      }
      while(*line){
            if(!isspace((unsigned char) *line)){
                  return 0;
                 
            }
             line++;
           

      }
       return 1;
}
/*
this functions takes in 3 tokens the opcode op1 and op2 and a labeltable. It uses this input to 
encode instructions into 4 digit hexadecimal words it handles instructions that 0,1 or 2 operands 
. It first extracts the opcode and checks to which category of operand number it belongs to. Once 
that is done we then check if the operand is a register,immediate or label and handle it according so.
We do this for operand1 and operand 2 depending on the opcode.The first hex digit(leftmost) of the word
is the opcode while the 3 right most digits are part of the operand. We then write the formatted 
hex instruction to the word pointer.
*/
int encode_instruction(char *opcode,char *operand1,char
       *operand2,LabelTable *ltable, uint16_t *word0, uint16_t *word1, int *WC){
       uint16_t hexopcode;
       uint16_t reg;
       uint16_t val;
       uint16_t dest;
       uint16_t src;
       uint16_t reg2;
       if(!opcode|| !word0||!word1|| !WC ||!ltable||!word0||!word1){
            return 0;  //check null pointer
       }
       *word0=0;
       *word1=0; //clear pointers
       *WC=0;
                   
       if(!decode_opcode(opcode,&hexopcode)){ //decode opcode to hex
            fprintf(stderr,"Unkown Opcode: %s\n",opcode);
            return 0;
       }
       *WC= word_count(opcode); // check instruction word count
       //0 operand instructions ADD CMP HLT INC DEC AND IOR SHL SHR
       if(*WC==1 && (hexopcode== 0x0 || hexopcode== 0x1 || hexopcode== 0x7 ||
            hexopcode== 0x8 ||hexopcode== 0x9 ||hexopcode== 0xA ||
            hexopcode== 0xB ||hexopcode== 0xC ||hexopcode== 0xD)){
            if(operand1[0] != '\0' || operand2[0] != '\0'){
                  fprintf(stderr,"Used operands on 0 operand instruction for %s\n",opcode);
                        return 0;

            }
              *word0= (uint16_t)(hexopcode<<12); //format word0
              return 1;

            }
      if (hexopcode ==0x4 || hexopcode== 0x5 || hexopcode== 0x6|| //1 operand instructions JMP,JEZ,JPS,MXT,MXF
          hexopcode== 0xE ||hexopcode== 0xF){
            if(operand1[0] == '\0' || operand2[0] != '\0'){
                  fprintf(stderr,"Used operand2 on 1 operand instruction for %s\n",opcode);
                        return 0;

            }
            if(reg_code(operand1,&reg)){ //check if operand is register
                  val=reg;
            }
            
            else if(!string_tohex(operand1,&val)){
                    if(!lookuplabel(ltable,operand1,&val)){ //check if immediate or label
                  fprintf(stderr,"SYTNAX ERROR %s\n",operand1);
                  return 0;
              }
           }

           
           *word0 =(uint16_t) ((hexopcode<<12) | (val & 0x0FFF)); // format to opcode-operand
           *WC=1;
           return 1;

      }

      if(hexopcode== 0x02|| hexopcode == 0x03){ //two word instructions with two operands used.
            if(operand1[0]== '\0' || operand2[0] == '\0'){
                  fprintf(stderr,"Missing operands on 2 operand instruction for %s\n",opcode);
                        return 0;

            }

            if(reg_code(operand1,&reg)){
                  dest=(uint16_t)reg; //check if operand is register
            }
            else if(!string_tohex(operand1,&dest)){
                   if(!lookuplabel(ltable,operand1,&dest)){
                  fprintf(stderr,"SYTNAX ERROR %s\n",operand1); //check if immediate or label
                  return 0;
              }
            }

          if(reg_code(operand2,&reg2)){ //check if operand is register
            src=(uint16_t)reg2;
          }
          else if(!string_tohex(operand2,&src)){
                   if(!lookuplabel(ltable,operand2,&src)){
                  fprintf(stderr,"SYTNAX ERROR %s\n",operand2); //check if immediate or label
                  return 0;
              }
            }
            *word0= (uint16_t)((hexopcode<<12)|(dest &0x0FFF)); //destination address and opcode
            *word1=src;     //word1 is source
            *WC=2;
            return 1;

      }
      fprintf(stderr,"Invalid Instruction %s\n",opcode); //fail case 
      return 0;

}

// takes an operand token and checks if the operand is a 4 hex
// digit number formatted in 0xXXXX 
int string_tohex(const char *s, uint16_t *result){
      char *end;
      unsigned long value;
      if (!s || !result)
         return 0;

      errno= 0;
      value= strtoul(s,&end,0);//convert string to hex

      if(errno != 0)
          return 0;
      if(end == s || *end != '\0') //conversioN failed
         return 0;

      if(value > 0xFFFF){ //can't be larger than FFF
       return 0;}
       
       *result=(uint16_t)value;
       return 1;


}

// takes an operand token and checks if the operand 
// is a register. the only registers A(location 000),
//B(location 001) and IX(location 002)
int reg_code(const char *s, uint16_t *result){
      if(!s || !result) //check null pointer
        return 0;

      if(strcmp(s,"A")== 0){
         *result=0;
         return 1;
      }
     if(strcmp(s,"B")== 0){
         *result=1;
         return 1;
      }
   if(strcmp(s,"IX")== 0){
         *result=2;
         return 1;
      }

      return 0;
}

//takes an opcode token and writes a decoded 1 hex digit opcode
//acording to the VESP ISA
int decode_opcode(const char *opcode, uint16_t *out){
      if(strcmp(opcode,"ADD") == 0){
         *out= 0x0;
         return 1;
      }
      else if(strcmp(opcode,"CMP") == 0){
         *out= 0x1;
         return 1;
      }
      else if(strcmp(opcode,"LDA") == 0){
         *out= 0x2;
         return 1;
      }
      else if(strcmp(opcode,"MOV") == 0){
         *out= 0x3;
         return 1;
      }
      else if(strcmp(opcode,"JMP") == 0){
         *out= 0x4;
         return 1;
      }
      else if(strcmp(opcode,"JEZ") == 0){
         *out= 0x5;
         return 1;
      }
      else if(strcmp(opcode,"JPS") == 0){
         *out= 0x6;
         return 1;
      }
      else if(strcmp(opcode,"HLT") == 0){
         *out= 0x7;
         return 1;
      }
      else if(strcmp(opcode,"INC") == 0){
         *out= 0x8;
         return 1;
      }
      else if(strcmp(opcode,"DEC") == 0){
         *out= 0x9;
         return 1;
      }
      else if(strcmp(opcode,"AND") == 0){
         *out= 0xA;
         return 1;
      }
      else if(strcmp(opcode,"IOR") == 0){
         *out= 0xB;
         return 1;
      }
      else if(strcmp(opcode,"SHL") == 0){
         *out= 0xC;
         return 1;
      }
      else if(strcmp(opcode,"SHR") == 0){
         *out= 0xD;
         return 1;
      }
      else if(strcmp(opcode,"MXF") == 0){
         *out= 0xE;
         return 1;
      }
      else if(strcmp(opcode,"MXT") == 0){
         *out= 0xF;
         return 1;
      }

     return 0;
             

}
// counts how many words an instruction takes only LDA and MOV take two words
int word_count(const char *opcode){
      int result= 1; //assume all other opcodes use 1 word
      if(!opcode || opcode[0]=='\0'){
            return 0;
      }
      if(strcmp(opcode,"LDA") == 0 || strcmp(opcode,"MOV")==0){
           result= 2;
      }

      return result;
}


// this function creates a new entry in the labeltable by giving it the
// table label name and current PC. This is used by main() to build a labeltable in PASS1
int managelabel(LabelTable *t,const char *label, uint16_t PC){
      if(!t || !label){ // check for null pointer
            return 0;
      }
      if (t->count >= 100){ //max number of labels is 100
            fprintf(stderr,"You've Exceeded the amount of Labels this assembler can use");
            return 0;

      }
      for(int i =0; i < t->count; i++){
        if(strcmp(t->table[i].name,label)== 0 ){
        fprintf(stderr,"Cannot Use a name for a Label Twice"); //check for duplicate labels
        return 0;
      }
      }
      strncpy(t->table[t->count].name,label,31); // update labeltable
      t->table[t->count].name[31]='\0';
      t->table[t->count].address=PC;
      t->count++;
      return 1;


}
// looks up a memory location based on a label name and labeltable
int lookuplabel(const LabelTable *t, const char *label, uint16_t *address){
        int result=0;
      for(int i=0; i <t->count;i++){
            if(strcmp(t->table[i].name,label)==0){ // search through labeltable array
               *address= t->table[i].address;
               result=1;
            }
        }

        return result;

}


//checks if a line is a label by looking for a semicolon
int is_label_line(char *line)
{
      int flag = 0;
      int i = 0;

      while (line[i] != '\0')
      {
            if (line[i] == ':')
            {
                  flag = 1;
            }
            i++;
      }
      return flag;
}


/* The purpose of the function is to tokenize a cleaned up line to seperate the opcode operand1 and operand2 of the
instruction line. It grabs each according string from the line by traversing the line and writing to the opcode
op1 and op1 pointers. These tokens will be used by the decode and encode functions.
*/
int tokenizeline(char *line, char *opcode, char *operand1, char *operand2)
{
      int i = 0;
      int k = 0;
      opcode[0]='\0';
      operand1[0]='\0';
      operand2[0]='\0';  //pre cleans token pointers

      if (line == NULL)
            return 0;

      while (line[i] != '\0' && isspace((unsigned char)line[i])){
            i++; // finds first real instruction character of line
      }

      if (line[i] == '\0'){
            return 0;
      }
      if (is_label_line(line)){ //checks if line is a token if so null terminate tokens
          opcode[0] = '\0';     // in main() we then call managelabel(line) so we then clean the line to only have the label name
          operand2[0] = '\0';
           k = 0;
          while (line[i] != '\0' && isspace((unsigned char)line[i])) {
            i++;
          }
           while (line[i] != '\0' && line[i] != ':' && k < 63) {  //find label name
             operand1[k++] = line[i++];
            }
          operand1[k] = '\0';

          return 1; // tells you if line was a label so skip and handle at main
}

      for (int j = 0; j < 3 && line[i] != '\0' && !isspace((unsigned char)line[i]); j++){
            opcode[j] = line[i]; // grab opcode 
            i++;
            k=j+1;
      }
      opcode[k] = '\0';
      while (line[i] != '\0' && isspace((unsigned char)line[i])){
            i++; // remove whitespace till first operand
      }
      if(line[i] == '\0'){
            return 0;
      }
      k=0;
      while (line[i] != '\0' && !isspace((unsigned char)line[i]) &&
             line[i] != ','){ // grabs first operand
            operand1[k++] = line[i++];
      }
      operand1[k]='\0';
      while(line[i] != '\0' && (isspace((unsigned char)line[i]) ||
             line[i] == ',')){ //remove white space till second operand
            i++;
      }
       if(line[i] == '\0'){
            operand2[0]= '\0';
            return 0;
      }
      k = 0;
      while (line[i] != '\0' && !isspace((unsigned char)line[i]) &&
             line[i] != ','){ // grabs second operand
            operand2[k++] = line[i++];
      }
      operand2[k] = '\0'; 
      return 0;
}

// The purpose of this function is to clean up the lines of input.asm and remove any comments or whitespace.
void processline(char *line)
{
      int i = 0;
      int j;
      while (line[i] != '\0' && line[i] != '\n')
      {                                   //find the null terminator character or find end of line
            if (line[i] == '#')
            {                    //find comment
                  j = i - 1;
                  line[i] = '\0';
                  while (j >= 0 && isspace((unsigned char)line[j])) 
                  {              //go back until we find the last instruction chracter of the line and null terminate the string to make it shorter
                        j--;
                  }

                  line[j + 1] = '\0';
                  return;
            }
            i++;
      }
      if (line[i] == '\n') //end of line case
      {
            line[i] = '\0';
      }

      j = i - 1;
      while (j >= 0 && isspace((unsigned char)line[j]))
      {
            j--;    //go back until we find the last instruction chracter of the line and null terminate the string to make it shorter
      }
      line[j + 1] = '\0';
}


/*
The purpose of this function is control the program flow of the assembler.
The function first opens the inputasm file and creates an output.vesp file.
it then reads through the whole inputasm file(PASS 1) to find all labels in 
the program and build the LabelTable. After PASS 1, the second pass tokenizes
all the intstructions in the file and encodes them to 4 digit hex words. 
It then writes these 4 digit hex words to the output.vesp file.

*/
int main(int argc, char *argv[])
{
   if (argc != 2) { //makes sure user passed input.asm file
     fprintf(stderr, "Usage: %s <input.asm>\n", argv[0]);
     return 1;
     }    

      uint16_t PC=0x020; //program counter
      int wc; //word count per instruction 
      uint16_t word0;
      uint16_t word1; //only for LDA and MOV
      LabelTable labeltable; // data structure for tracking label memory locations
      tableinit(&labeltable); // initiliaze labeltable
      FILE *inputasm = fopen(argv[1], "r"); // start of routine I/O setup 
      if(!inputasm){
            perror("fopen error on input.asm");
            return 1;
      }
      char outname[512]; //uses same file name as input file name but as outname.vesp
      strncpy(outname, argv[1], sizeof(outname) - 1);
       outname[sizeof(outname) - 1] = '\0';
       char *dot = strrchr(outname, '.');

       if (dot && strcmp(dot, ".asm") == 0) {
             strcpy(dot, ".vesp");
        } 

      else {
           strcat(outname, ".vesp");
      }

      FILE *outputvesp = fopen(outname, "w");//create vesp.output file

       if(!outputvesp){
            perror("fopen error on output.vesp");
            fclose(inputasm);
            return 1;
      }                              //end of routine I/O setup  

      char line[256];
      char opcode[8];
      char operand1[64];
      char operand2[64]; // split line to opcode op1 op2 when tokenizing

      while (fgets(line, sizeof(line), inputasm) != NULL)
      { 
            processline(line); // clean line up remove comments trailing whitespace

            if(is_empty(line)){
                  continue;
            }
            if(tokenizeline(line,opcode,operand1,operand2)){
                  managelabel(&labeltable,operand1,PC);
                  continue; // if we find a label defintion skip tokenize and create labeltable entry
            }

            if(opcode[0] == '\0'){
                  continue; //lines with no operation edge case
            }



            PC+=word_count(opcode); // after tokenizing instruction we count how many words
                                     // the instruction takes to manage memory location for label
      }
      rewind(inputasm); // rewind to start of inputasm file
      PC=0x0020;  //reset PC to 0x0020 after counting word counts and creating labels
      fprintf(outputvesp,"# Version\n" "version 2.0\n\n" // print vesp header
      "# Start address\n" "startaddress 020\n\n"
       "# Instructions\n" "--\n");
      //pass2
        while (fgets(line, sizeof(line), inputasm) != NULL)
      { 
            processline(line);
            if(is_empty(line)){
                  continue;
            }
            if(tokenizeline(line,opcode,operand1,operand2)){
                  continue; //tokenize line so that we may decode and encode instructions to hex.
            }
            

            if(opcode[0] == '\0'){
                  continue; // no operation edge case
            }
            if (!encode_instruction(opcode,operand1,operand2,&labeltable,&word0,&word1,
            &wc)){                       // this is the encode process it takes in the opcode op1 and op2 and comes out with two words that 
                                         // we write to output.vesp
                  fprintf(stderr,"Assembly failed on opcode %s\n",opcode);
                  fclose(inputasm);
                  fclose(outputvesp); 
                  return 1;
            }
            fprintf(outputvesp,"%04X\n",word0); 
            if (wc==2){ //if LDA and MOV use word1
                  fprintf(outputvesp,"%04X\n",word1);  //write to output.vesp
            }

            PC+=(uint16_t)wc; //keep track of memory locations

      }
      fprintf(outputvesp,"--\n"); 
      fclose(inputasm);       // close standard I/O
      fclose(outputvesp);
      return 0;
}
