
#include <stdio.h>
#include <string.h>
#include "s2html_event.h"
//Predefined Size
#define SIZE_OF_SYMBOLS (sizeof(symbols))
#define SIZE_OF_OPERATORS (sizeof(operators))
#define WORD_BUFF_SIZE	100

/********** Internal states and event of parser **********/
typedef enum
{
	PSTATE_IDLE,
	PSTATE_PREPROCESSOR_DIRECTIVE,
	PSTATE_SUB_PREPROCESSOR_MAIN,
	PSTATE_SUB_PREPROCESSOR_RESERVE_KEYWORD,
	PSTATE_SUB_PREPROCESSOR_ASCII_CHAR,
	PSTATE_HEADER_FILE,
	PSTATE_RESERVE_KEYWORD,
	PSTATE_NUMERIC_CONSTANT,
	PSTATE_STRING,
	PSTATE_SINGLE_LINE_COMMENT,
	PSTATE_MULTI_LINE_COMMENT,
	PSTATE_ASCII_CHAR
}pstate_e;

/********** global variables **********/

// parser state variable 
static pstate_e state = PSTATE_IDLE;

// sub state is used only in preprocessor state 
static pstate_e state_sub = PSTATE_SUB_PREPROCESSOR_MAIN;

//event variable to store event and related properties 
static pevent_t pevent_data;
static int event_data_idx=0;
//String word size
static char word[WORD_BUFF_SIZE];
static int word_idx=0;

static int directive_done = 0;  // 1 once the directive word (#include...) has been emitted 
static int is_include = 0;      // 1 if the directive word was "include" used for headers later

//Reserve keywords lookup
static char* res_kwords_data[] = {"const", "volatile", "extern", "auto", "register",
   						   "static", "signed", "unsigned", "short", "long", 
						   "double", "char", "int", "float", "struct", 
						   "union", "enum", "void", "typedef", ""
						  };

//Other reserve keywords lookup
static char* res_kwords_non_data[] = {"goto", "return", "continue", "break", 
							   "if", "else", "for", "while", "do", 
							   "switch", "case", "default","sizeof", ""
							  };
//Operators and symbols lookup
static char operators[] = {'/', '+', '*', '-', '%', '=', '<', '>', '~', '&', ',', '!', '^', '|'};
static char symbols[] = {'(', ')', '{', '[', ':'};

/********** state handlers **********/
pevent_t * pstate_idle_handler(FILE *fd, int ch);
pevent_t * pstate_single_line_comment_handler(FILE *fd, int ch);
pevent_t * pstate_multi_line_comment_handler(FILE *fd, int ch);
pevent_t * pstate_numeric_constant_handler(FILE *fd, int ch);
pevent_t * pstate_string_handler(FILE *fd, int ch);
pevent_t * pstate_header_file_handler(FILE *fd, int ch);
pevent_t * pstate_ascii_char_handler(FILE *fd, int ch);
pevent_t * pstate_reserve_keyword_handler(FILE *fd, int ch);
pevent_t * pstate_preprocessor_directive_handler(FILE *fd, int ch);
pevent_t * pstate_sub_preprocessor_main_handler(FILE *fd, int ch);

/********** Utility functions **********/

//function to check if given word is reserved key word
static int is_reserved_keyword(char *word)
{
	int idx = 0;

	// search for data type reserved keyword
	while(*res_kwords_data[idx])
	{
		if(strcmp(res_kwords_data[idx++], word) == 0)
			return RES_KEYWORD_DATA;
	}
	idx = 0; // reset index
	// search for non data type reserved key word
	while(*res_kwords_non_data[idx])
	{
		if(strcmp(res_kwords_non_data[idx++], word) == 0)
			return RES_KEYWORD_NON_DATA;
	}

	return 0; // word did not match, return false
}

//function to check symbols 
static int is_symbol(char c)
{
	int idx;
	//Search in symbols character array
	for(idx = 0; idx < SIZE_OF_SYMBOLS; idx++)
	{
		if(symbols[idx] == c)
			return 1;//If found
	}
	return 0;//If not found
}

//function to check operator
static int is_operator(char c)
{
	int idx;
	for(idx = 0; idx < SIZE_OF_OPERATORS; idx++)
	{
		if(operators[idx] == c)
			return 1;//If found
	}

	return 0;//If not found
}

 //To set parser event
static void set_parser_event(pstate_e s, pevent_e e)
{
	//Add null at end of event_data
	pevent_data.data[event_data_idx] = '\0';
	//Store data length
	pevent_data.length = event_data_idx;
	//Reset index
	event_data_idx = 0;
	//Set state and type
	state = s;
	pevent_data.type = e;
}


/************ Event functions **********/

/* This function parses the source file and generate 
 * event based on parsed characters and string
 */
pevent_t *get_parser_event(FILE *fd)
{
	int ch, pre_ch;
	//Intitally NULL
	pevent_t *evptr = NULL;
	//Read char by char
	//Switch to parser event after finding the parser state
	while((ch = fgetc(fd)) != EOF)
	{
		//Return what the respective state handler returns
		switch(state)
		{
			case PSTATE_IDLE :
				if((evptr = pstate_idle_handler(fd, ch)) != NULL)
					return evptr;
				break;
			case PSTATE_SINGLE_LINE_COMMENT :
				if((evptr = pstate_single_line_comment_handler(fd, ch)) != NULL)
					return evptr;
				break;
			case PSTATE_MULTI_LINE_COMMENT :
				if((evptr = pstate_multi_line_comment_handler(fd, ch)) != NULL)
					return evptr;
				break;
			case PSTATE_PREPROCESSOR_DIRECTIVE :
				if((evptr = pstate_preprocessor_directive_handler(fd, ch)) != NULL)
					return evptr;
				break;
			case PSTATE_RESERVE_KEYWORD :
				if((evptr = pstate_reserve_keyword_handler(fd, ch)) != NULL)
					return evptr;
				break;
			case PSTATE_NUMERIC_CONSTANT :
				if((evptr = pstate_numeric_constant_handler(fd, ch)) != NULL)
					return evptr;
				break;
			case PSTATE_STRING :
				if((evptr = pstate_string_handler(fd, ch)) != NULL)
					return evptr;
				break;
			case PSTATE_HEADER_FILE :
				if((evptr = pstate_header_file_handler(fd, ch)) != NULL)
					return evptr;
				break;
			case PSTATE_ASCII_CHAR :
				if((evptr = pstate_ascii_char_handler(fd, ch)) != NULL)
					return evptr;
				break;
				//Default at IDLE
			default : 
				printf("unknown state\n");
				state = PSTATE_IDLE;
				break;
		}
	}

	// end of file is reached, move back to idle state and set EOF event
	set_parser_event(PSTATE_IDLE, PEVENT_EOF);

	return &pevent_data; // return final event
}


/********** IDLE state Handler **********
 * Idle state handler identifies
 ****************************************/

pevent_t * pstate_idle_handler(FILE *fd, int ch)
{
	int pre_ch;
	switch(ch)
	{
		case '\'' : // begining of ASCII char 
				if(event_data_idx) // we have regular exp in buffer first process that
				{
					ungetc(ch,fd);//Unget the '
					//Set parser event to regular exp
					set_parser_event(PSTATE_IDLE, PEVENT_REGULAR_EXP);
					//return 
					return &pevent_data;
				}
				else  
				{
					//Set state as ASCII Char and append data to pevent_data.data
					state = PSTATE_ASCII_CHAR;
					pevent_data.data[event_data_idx++] = ch;
				}
		break;
		case '/' :
			pre_ch = ch;
			if((ch = fgetc(fd)) == '*') // multi line comment
			{
				if(event_data_idx) // we have regular exp in buffer first process that
				{
					fseek(fd, -2L, SEEK_CUR); // unget chars
					set_parser_event(PSTATE_IDLE, PEVENT_REGULAR_EXP);
					return &pevent_data;
				}
				else //	multi line comment begin 
				{
					 //Set state and append data
					state = PSTATE_MULTI_LINE_COMMENT;
					pevent_data.data[event_data_idx++] = pre_ch;
					pevent_data.data[event_data_idx++] = ch;
				}
			}
			else if(ch == '/') // single line comment
			{
				if(event_data_idx) // we have regular exp in buffer first process that
				{
					fseek(fd, -2L, SEEK_CUR); // unget chars
					set_parser_event(PSTATE_IDLE, PEVENT_REGULAR_EXP);
					return &pevent_data;
				}
				else //	single line comment begin
				{
					//Set state and append data
					state = PSTATE_SINGLE_LINE_COMMENT;
					pevent_data.data[event_data_idx++] = pre_ch;
					pevent_data.data[event_data_idx++] = ch;
				}
			}
			else // it is regular exp
			{
				pevent_data.data[event_data_idx++] = pre_ch;
				pevent_data.data[event_data_idx++] = ch;
			}
			break;
		case '#' :
				if(event_data_idx) // we have regular exp in buffer first process then
				{
					ungetc(ch,fd);
					set_parser_event(PSTATE_IDLE, PEVENT_REGULAR_EXP);
					return &pevent_data;
				}
				else
				{
					//Set state as preprocessor directive and sub state as main for # part
					state = PSTATE_PREPROCESSOR_DIRECTIVE;
					state_sub = PSTATE_SUB_PREPROCESSOR_MAIN;
					//Reset word_idx,directive done and is_include and append data 
					word_idx =0;
					directive_done=0;
					is_include = 0;
					pevent_data.data[event_data_idx++] = ch;
				}
			break;
		case '\"' :
			if(event_data_idx) // we have regular exp in buffer first process that
			{
				ungetc(ch,fd);
				set_parser_event(PSTATE_IDLE, PEVENT_REGULAR_EXP);
				return &pevent_data;
			}
			else  
			{
				//Set state and append data
				state = PSTATE_STRING;
				pevent_data.data[event_data_idx++] = ch;
			}
			break;

		case '0' ... '9' : // detect numeric constant
			if(event_data_idx) // we have regular exp in buffer first process that
			{
				ungetc(ch,fd);
				set_parser_event(PSTATE_IDLE, PEVENT_REGULAR_EXP);
				return &pevent_data;
			}
			else  
			{//Set state and append data
				state = PSTATE_NUMERIC_CONSTANT;
				pevent_data.data[event_data_idx++] = ch;
			}
			break;
		case 'A'...'Z':
		case '_':
		case 'a' ... 'z' : // could be reserved key word
			if(event_data_idx) // we have regular exp in buffer first process that
			{
				ungetc(ch,fd);
				set_parser_event(PSTATE_IDLE, PEVENT_REGULAR_EXP);
				return &pevent_data;
			}
			else  
			{
				state = PSTATE_RESERVE_KEYWORD;
				pevent_data.data[event_data_idx++] = ch;
				word[word_idx++]=ch;
			}
			break;
		default : // Assuming common text starts by default.
			pevent_data.data[event_data_idx++] = ch;
			break;
	}

	return NULL;
}
//To handle #include #define 
pevent_t * pstate_preprocessor_directive_handler(FILE *fd, int ch)
{
	//Here we have a sub states to handle the preprocessor main and the file name
	int tch;
	switch(state_sub)
	{
		case PSTATE_SUB_PREPROCESSOR_MAIN :
			return pstate_sub_preprocessor_main_handler(fd, ch);
		case PSTATE_SUB_PREPROCESSOR_RESERVE_KEYWORD :
			return pstate_reserve_keyword_handler(fd, ch);
		case PSTATE_SUB_PREPROCESSOR_ASCII_CHAR :
			return pstate_ascii_char_handler(fd, ch);
		default :
				printf("unknown state\n");
				state = PSTATE_IDLE;
	}

	return NULL;
}
pevent_t * pstate_sub_preprocessor_main_handler(FILE *fd, int ch)
{
	int next;

	if(!directive_done)
	{
		// still reading the directive word; '#' is already in the buffer
		if((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z'))
		{
			//Append data while checking buffer size
			if(word_idx < WORD_BUFF_SIZE - 1 && event_data_idx < PEVENT_DATA_SIZE - 1)
			{
				pevent_data.data[event_data_idx++] = ch;
				word[word_idx++] = ch;
			}
			return NULL;
		}

		//word ended: remember what it was, then emit it
		word[word_idx] = '\0';
		word_idx = 0;
		//Check if word is include
		is_include = (strcmp(word, "include") == 0);
	   //Set directive_done
		directive_done = 1;
		ungetc(ch, fd);
		//Set parser state and event
		set_parser_event(PSTATE_PREPROCESSOR_DIRECTIVE, PEVENT_PREPROCESSOR_DIRECTIVE);
		return &pevent_data;
	}

	//rest of the directive line
	switch(ch)
	{
		case '\n':
			ungetc(ch, fd);
			if(event_data_idx) //flush pending text, stay in the directive
			{
				set_parser_event(PSTATE_PREPROCESSOR_DIRECTIVE, PEVENT_REGULAR_EXP);
				return &pevent_data;
			}
			//nothing pending: the line is over
			directive_done = 0;
			is_include = 0;
			state = PSTATE_IDLE;
			return NULL;

		case '<':
		case '\"':
			if(!is_include) //not an include: ordinary character
			{
				pevent_data.data[event_data_idx++] = ch;
				break;
			}
			if(event_data_idx) //flush pending whitespace first
			{
				ungetc(ch, fd);
				set_parser_event(PSTATE_PREPROCESSOR_DIRECTIVE, PEVENT_REGULAR_EXP);
				return &pevent_data;
			}
			state = PSTATE_HEADER_FILE;
			is_include = 0; // only the first header on the line
			if(ch == '<')
				pevent_data.property = STD_HEADER_FILE;
			else
			{
				pevent_data.property = USER_HEADER_FILE;
				pevent_data.data[event_data_idx++] = ch; // keep the opening quote 
			}
			return NULL;

		case '\\': // line continuation: keep the next char, even a newline 
			pevent_data.data[event_data_idx++] = ch;
			if((next = fgetc(fd)) != EOF)
				pevent_data.data[event_data_idx++] = next;
			break;

		default:
			//Append characters
			pevent_data.data[event_data_idx++] = ch;
			break;
	}

	// buffer nearly full: flush so it can't overflow 
	if(event_data_idx >= PEVENT_DATA_SIZE - 2)
	{
		set_parser_event(PSTATE_PREPROCESSOR_DIRECTIVE, PEVENT_REGULAR_EXP);
		return &pevent_data;
	}

	return NULL;
}
pevent_t * pstate_header_file_handler(FILE *fd, int ch)
{
	//decide which character closes the header
	char end = (pevent_data.property == STD_HEADER_FILE) ? '>' : '\"';
	//closing delimiter found: the header name is complete
	if(ch == end)
	{
		//Keep the closing quote in the data
		if(pevent_data.property == USER_HEADER_FILE)
			pevent_data.data[event_data_idx++] = ch;  //keep closing quote
		//Give the token but dont leave preprocessor directive
		set_parser_event(PSTATE_PREPROCESSOR_DIRECTIVE, PEVENT_HEADER_FILE);
		return &pevent_data;
	}
	if(ch == '\n')        //unclosed: emit as plain text, let the line end 
	{
		ungetc(ch, fd);
		pevent_data.property = 0;
		//Display as plain text
		set_parser_event(PSTATE_PREPROCESSOR_DIRECTIVE, PEVENT_REGULAR_EXP);
		return &pevent_data;
	}
	//Check data bounds
	if(event_data_idx < PEVENT_DATA_SIZE - 1)
		pevent_data.data[event_data_idx++] = ch;
	return NULL;
}
pevent_t * pstate_reserve_keyword_handler(FILE *fd, int ch)
{
	/*switch case here to store words
	 * return event data at the end of event
	 * else return NULL
	 */
	//Collect reserved keyword return value
	int kw;
	switch(ch)
	{
		//Get alpha num value or underscore
		case 'A'...'Z':
		case 'a'...'z':
		case '0'...'9':
		case '_':
			pevent_data.data[event_data_idx++] = ch;
			if(word_idx<WORD_BUFF_SIZE)
				word[word_idx++]=ch;
		break;
		//else end word
		default :  
			ungetc(ch, fd);
			word[word_idx]='\0';
			word_idx=0;
			//printf("word=[%s]\n", word);
			kw =is_reserved_keyword(word);
			//Check if it is reserve keyword or not and assign state accordingly
			if(kw)
			{
				pevent_data.property=kw;
				set_parser_event(PSTATE_IDLE,PEVENT_RESERVE_KEYWORD);
			}
			else
			{
				set_parser_event(PSTATE_IDLE,PEVENT_REGULAR_EXP);
				pevent_data.property=kw;
			}
		return &pevent_data;
	}
	return NULL;
}
pevent_t * pstate_numeric_constant_handler(FILE *fd, int ch)
{
	/* Switch case here to store digits
	 * return event data at the end of event
	 * else return NULL
	 */
	//Numeric constant
	switch(ch)
	{
		case 'A'...'F':
		//case 'a'...'f':
		//case 'u':
		//case 'l':
		case 'x':
		case 'X':
		case 'U':
		case 'L':
		case '0'...'9':
		case '.':
		//Append number or symbol
			pevent_data.data[event_data_idx++] = ch;
		break;
		//else go to idle state
		default :  
			ungetc(ch, fd);
			set_parser_event(PSTATE_IDLE,PEVENT_NUMERIC_CONSTANT);
			return &pevent_data;
	}
	return NULL;
}
pevent_t * pstate_string_handler(FILE *fd, int ch)
{
	/* A switch case here to store string
	 * return event data at the end of event
	 * else return NULL
	 */
	//Store previous character also
	int pre_ch;
	pre_ch=ch;
	switch(ch)
	{
		//For backslash
		case '\\':
			if((ch=fgetc(fd))!=EOF)
			{
				//Store it
				pevent_data.data[event_data_idx++] = pre_ch;
				pevent_data.data[event_data_idx++] = ch;
			}	
		break;
		//If " string ends
		case '\"' : 
			pevent_data.data[event_data_idx++] = ch;
			set_parser_event(PSTATE_IDLE, PEVENT_STRING);
			return &pevent_data;
		//if \n string ends and set to regular expression
		case '\n' :
			ungetc(ch, fd);
			set_parser_event(PSTATE_IDLE, PEVENT_REGULAR_EXP);
			return &pevent_data;
		//Append other characters
		default : 
			pevent_data.data[event_data_idx++] = ch;
			break;
	}

	return NULL;

}

pevent_t * pstate_single_line_comment_handler(FILE *fd, int ch)
{
	//Get single line comments
	int pre_ch;
	switch(ch)
	{
		case '\n' : // single line comment ends here 
			pre_ch = ch;
			pevent_data.data[event_data_idx++] = ch;
			set_parser_event(PSTATE_IDLE, PEVENT_SINGLE_LINE_COMMENT);
			return &pevent_data;
		default :  // collect single line comment chars
			pevent_data.data[event_data_idx++] = ch;
			break;
	}

	return NULL;
}
pevent_t * pstate_multi_line_comment_handler(FILE *fd, int ch)
{
	int pre_ch;
	switch(ch)
	{
		case '*' :// comment might end here 
			pre_ch = ch;
			pevent_data.data[event_data_idx++] = ch;
			if((ch = fgetc(fd)) == '/')
			{
				pre_ch = ch;
				pevent_data.data[event_data_idx++] = ch;
				set_parser_event(PSTATE_IDLE, PEVENT_MULTI_LINE_COMMENT);
				return &pevent_data;
			}
			else // multi line comment string still continued
			{
				pevent_data.data[event_data_idx++] = ch;
			}
			break;
		case '/' :
			// go back by two steps and read previous char
			fseek(fd, -2L, SEEK_CUR); // move two steps back
			pre_ch = fgetc(fd); // read a char
			fgetc(fd); // to come back to current offset

			pevent_data.data[event_data_idx++] = ch;
			if(pre_ch == '*')
			{
				set_parser_event(PSTATE_IDLE, PEVENT_MULTI_LINE_COMMENT);
				return &pevent_data;
			}
			break;
		default :  // collect multi-line comment chars
			pevent_data.data[event_data_idx++] = ch;
			break;
	}

	return NULL;
}
pevent_t * pstate_ascii_char_handler(FILE *fd, int ch)
{
	/* Switch case here to store ASCII chars
	  return event data at the end of event
	  else return NULL
	 */
	int pre_ch;
	pre_ch=ch;
	switch(ch)
	{
		case '\\':
		//Store backslash
			if((ch=fgetc(fd))!=EOF)
			{
				pevent_data.data[event_data_idx++] = pre_ch;
				pevent_data.data[event_data_idx++] = ch;
			}	
		break;
		case '\'' : 
		//ASCII Char ends
			pevent_data.data[event_data_idx++] = ch;
			set_parser_event(PSTATE_IDLE, PEVENT_ASCII_CHAR);
			return &pevent_data;
		case '\n' :
		//If \n go to idle state
			ungetc(ch, fd);
			set_parser_event(PSTATE_IDLE, PEVENT_REGULAR_EXP);
			return &pevent_data;
		default : 
		//Store the characters
			pevent_data.data[event_data_idx++] = ch;
			break;
	}

	return NULL;

}
