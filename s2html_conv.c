
#include <stdio.h>
#include "s2html_event.h"
#include "s2html_conv.h"

// start_or_end_conv function definitation 
void html_begin(FILE* dest_fp, int type) // type => not used, but can be used to add differnet HTML tags 
{
	// Add HTML begining tags into destination file 
	fprintf(dest_fp, "<!DOCTYPE html>\n");
	fprintf(dest_fp, "<html lang=\"en-US\">\n");
	fprintf(dest_fp, "<head>\n");
	fprintf(dest_fp, "<title>%s</title>\n", "sode2html");
	fprintf(dest_fp, "<meta charset=\"UTF-8\">\n");
	fprintf(dest_fp, "<link rel=\"stylesheet\" href=\"styles.css\">\n");
	fprintf(dest_fp, "</head>\n");
	fprintf(dest_fp, "<body style=\"background-color:lightgrey;\">\n");
	fprintf(dest_fp, "<pre>\n");
}
void html_end(FILE* dest_fp, int type) // type => not used, but can be used to add differnet HTML tags 
{
	/* Add HTML closing tags into destination file */
	fprintf(dest_fp, "</pre>\n");
	fprintf(dest_fp, "</body>\n");
	fprintf(dest_fp, "</html>\n");
}

/* write a string to the HTML file, escaping characters that are special in HTML */
static void	s2file(FILE *fp, const char *s)
{
	while (*s)
	{
		switch (*s)
		{
			case '<': fputs("&lt;", fp);  break;
			case '>': fputs("&gt;", fp);  break;
			case '&': fputs("&amp;", fp); break;
			default:  fputc(*s, fp);      break;
		}
		s++;
	}
}
/* source_to_html function definition */
void source_to_html(FILE* fp, pevent_t *event)
{
	switch(event->type)
	{
		case PEVENT_PREPROCESSOR_DIRECTIVE:
			fprintf(fp, "<span class=\"preprocess_dir\">");
			s2file(fp, event->data);
			fprintf(fp, "</span>");
			break;
		case PEVENT_MULTI_LINE_COMMENT:
		case PEVENT_SINGLE_LINE_COMMENT:
			fprintf(fp, "<span class=\"comment\">");
			s2file(fp, event->data);
			fprintf(fp, "</span>");
			break;
		case PEVENT_STRING:
			fprintf(fp, "<span class=\"string\">");
			s2file(fp, event->data);
			fprintf(fp, "</span>");
			break;
		case PEVENT_HEADER_FILE:
			if(event->property == USER_HEADER_FILE)
			{
				fprintf(fp, "<span class=\"header_file\">");
				s2file(fp, event->data);
				fprintf(fp, "</span>");
			}
			else
			{
				fprintf(fp, "<span class=\"header_file\">&lt;");
				s2file(fp, event->data);
				fprintf(fp, "&gt;</span>");
			}
			break;
		case PEVENT_REGULAR_EXP:
		case PEVENT_EOF :
			s2file(fp, event->data);
			break;
		case PEVENT_NUMERIC_CONSTANT:
			fprintf(fp, "<span class=\"numeric_constant\">");
			s2file(fp, event->data);
			fprintf(fp, "</span>");
			break;
		case PEVENT_RESERVE_KEYWORD:
			if(event->property == RES_KEYWORD_DATA)
				fprintf(fp, "<span class=\"reserved_key1\">");
			else
				fprintf(fp, "<span class=\"reserved_key2\">");
			s2file(fp, event->data);
			fprintf(fp, "</span>");
			break;
		case PEVENT_ASCII_CHAR:
			fprintf(fp, "<span class=\"ascii_char\">");
			s2file(fp, event->data);
			fprintf(fp, "</span>");
			break;
		default :
			printf("Unknown event\n");
			break;
	}
}


