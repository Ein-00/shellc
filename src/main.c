#include<stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

// buffersize and delimiters

#define SH_RL_BUFFSIZE 1024
#define SH_TOK_BUFSIZE 64
#define SH_TOK_DELIM " \t\r\n\a"

// color definitioon for some debug print

#define RED     "\x1b[31m"
#define GREEN   "\x1b[32m"
#define YELLOW  "\x1b[33m"
#define BLUE    "\x1b[34m"
#define MAGENTA "\x1b[35m"
#define CYAN    "\x1b[36m"
#define RESET   "\x1b[0m"


//list of built in commands
char *built_str[]={
    "cd",
    "help",
    "exit"
};


void shellc_loop();


int main(int argc , char **argv){
    printf(RED "Starting Shellc.\n"RESET);
    shellc_loop();
    return EXIT_SUCCESS;
}

char *shellc_readline();
char **shellc_split_line(char *line);
int shellc_execute(char **line);

int shellc_cd(char **args);
int shellc_help(char **args);
int shellc_exit(char **args);



int(*built_func[])(char**)= {
    &shellc_cd,
    &shellc_help,
    &shellc_exit,
};

int shellc_num_builtins(){
    return sizeof(built_str)/sizeof(char*);
}
void shellc_loop(){
    char *line;
    char ** args;
    int status;
    do{
        printf(">");
        line = shellc_readline();
        args = shellc_split_line(line);
        // printf(MAGENTA"DEBUG PRINT"RESET"\n");
        // for (int i = 0 ; i < (sizeof(args)/sizeof(args[0])); i++){
        //     printf(YELLOW"%s"RESET,args[i] );
        // }
        // printf("\n");

        status = shellc_execute(args);
    }while(status);
}



char *shellc_readline(){
    int bufsize = SH_RL_BUFFSIZE;
    int position  = 0;
    char *buffer = malloc(sizeof(char) * bufsize);
    int c;

    if (!buffer){
        fprintf(stderr ,"shellc: Failed to allocate.\n");
        exit(EXIT_FAILURE);
    }
    while(1){
        c = getchar();
        if (c==EOF || c =='\n'){
            buffer[position] = '\0';
            return buffer;
        }else{
            buffer[position] = c;
        }
        position++;
        if (position >= bufsize){
            bufsize  += SH_RL_BUFFSIZE;
            buffer = realloc(buffer, bufsize);
            if (!buffer){
                fprintf(stderr ,"shellc : Failed to allocate.\n");
                exit(EXIT_FAILURE);
            }
        }
    }
}

//Below is a more compact version of the above code using getline
// char *shellc_readline(){
//     char *line = NULL;
//     ssize_t bufsize = 0;
//
//     if(getline(&line,&bufsize ,stdin )){
//         if(feof(stdin)){
//             exit(EXIT_SUCCESS);
//         }else{
//             perror("Failed to readline");
//             exit(EXIT_FAILURE);
//         }
//     }
//     return line;
//
// }
char **shellc_split_line(char *line){
    int bufsize  = SH_TOK_BUFSIZE, position = 0;
    char ** tokens  = malloc(bufsize* sizeof(char*));
    char *token;


    if (!tokens){
        fprintf(stderr, "Failed : Split buffer.\n" );
        exit(EXIT_FAILURE);
    }

    token = strtok(line,SH_TOK_DELIM );
    while(token !=NULL){
        tokens[position] = token;
        position++;

        if(position >= bufsize){
            bufsize += SH_TOK_BUFSIZE;
            tokens  = realloc(tokens,bufsize * sizeof(char) );
            if (!tokens){
                fprintf(stderr, "shellc : Allocation Error.\n");
                exit(EXIT_FAILURE);
            }
        }
        token = strtok(NULL,SH_TOK_DELIM );
    }
    tokens[position] = NULL;
    return tokens;
}



int shellc_launch(char **args){
    pid_t pid , wpid;
    int status;
    pid = fork();
    if(pid ==0 ){
        if (execvp(args[0],args ) == -1){
            perror("shellc");
        }
        exit(EXIT_FAILURE);
    }else if(pid <0){
        perror("shellc");
    }else {
        do{
            wpid =waitpid(pid,&status ,WUNTRACED );
        }while(!WIFEXITED(status) && !WIFSIGNALED(status));
    }
    return 1;

}


int shellc_cd(char **args){
    // printf("%s", args[1]);
  if (args[1] == NULL) {
    fprintf(stderr, "lsh: expected argument to \"cd\"\n");
  } else {
    if (chdir(args[1]) != 0) {
      perror("lsh");
    }
  }
  return 1;
}
int shellc_help(char **args){
    int i ;
    printf("Shellc.\nA simple shell made in C.\nThe following are some built in function calls:\n");
    for(i = 0 ; i< shellc_num_builtins() ;i++){
        printf("%s\n", built_str[i]);
    }
    printf("use the man command for information on other programs.\n");
    return 1;
}

int shellc_exit(char ** args){

    return 0;
}



int shellc_execute(char ** args){
    int i;

    if (args[0]== NULL){
        return 1;
    }

    for(i = 0 ; i < shellc_num_builtins() ; i++){
        if(strcmp(args[0] , built_str[i]) == 0){
            return (built_func[i](args));
        }
    }

    return shellc_launch(args);
}


