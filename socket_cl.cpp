//***************************************************************************
//
// Program example for subject Operating Systems
//
// Petr Olivka, Dept. of Computer Science, petr.olivka@vsb.cz, 2021
//
// Example of socket server/client.
//
// This program is example of socket client.
// The mandatory arguments of program is IP adress or name of server and
// a port number.
//
//***************************************************************************

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <fcntl.h>
#include <stdarg.h>
#include <poll.h>
#include <sys/socket.h>
#include <sys/param.h>
#include <sys/time.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <errno.h>
#include <netdb.h>
#include <pthread.h>
#include <ctype.h>

#define STR_CLOSE               "close"

//***************************************************************************
// log messages

#define LOG_ERROR               0       // errors
#define LOG_INFO                1       // information and notifications
#define LOG_DEBUG               2       // debug messages

// debug flag
int g_debug = LOG_INFO;

void log_msg( int t_log_level, const char *t_form, ... )
{
    const char *out_fmt[] = {
            "ERR: (%d-%s) %s\n",
            "INF: %s\n",
            "DEB: %s\n" };

    if ( t_log_level && t_log_level > g_debug ) return;

    char l_buf[ 1024 ];
    va_list l_arg;
    va_start( l_arg, t_form );
    vsprintf( l_buf, t_form, l_arg );
    va_end( l_arg );

    switch ( t_log_level )
    {
    case LOG_INFO:
    case LOG_DEBUG:
        fprintf( stdout, out_fmt[ t_log_level ], l_buf );
        break;

    case LOG_ERROR:
        fprintf( stderr, out_fmt[ t_log_level ], errno, strerror( errno ), l_buf );
        break;
    }
}

//***************************************************************************
// help

void help( int t_narg, char **t_args )
{
    if ( t_narg <= 1 || !strcmp( t_args[ 1 ], "-h" ) )
    {
        printf(
            "\n"
            "  Socket client example.\n"
            "\n"
            "  Use: %s [-h -d] ip_or_name port_number\n"
            "\n"
            "    -d  debug mode \n"
            "    -h  this help\n"
            "\n", t_args[ 0 ] );

        exit( 0 );
    }

    if ( !strcmp( t_args[ 1 ], "-d" ) )
        g_debug = LOG_DEBUG;
}

int  make_up(char *name)
{
    int count = 0;
    for (int i = 0; name[i]; i++)
    {
       if (name[i] == toupper((unsigned char)name[i]))
       {
        count ++;
       }
    }
    return count;
          
}

void producer_com(int l_sock_server)
{

    printf("Starting producer client\n");


    FILE *file = fopen("names.txt", "r");
    char line[256];
    while (fgets(line, sizeof(line), file)) {
     
        line[strcspn(line, "\r\n")] = 0;

        // Send name to server
        write(l_sock_server, line, strlen(line));
        printf("Sent to server: %s\n", line);

        // Wait for OK from server
        char ack[10];
        int ack_len = read(l_sock_server, ack, sizeof(ack) - 1);
        if (ack_len <= 0) {
            log_msg(LOG_INFO, "Server disconnected");
            break;
        }

        ack[ack_len] = '\0';
        if (strncmp(ack, "OK", 2) == 0) {
            log_msg(LOG_INFO, "Received OK from server");
        }

        sleep(1); // Simulate delay
    }
   fclose(file);
   
}

int duplicate(char * name)
{
    int count1 =0;
    FILE *file = fopen("names.txt", "r");
    char line[256];
    while (fgets(line, sizeof(line), file)) {
        line[strlen(line)] = 0;

        line[strcspn(line, "\r\n")] = 0;
        if(strcasecmp(line, name) == 0)
        {
            count1 ++;
        }
    }
    fclose(file);
    return count1;
}
void consumer_com(int l_sock_server)
{


    FILE *file = fopen("result.txt", "a"); 
    while (1) {
        // Wait for data from server
        char buffer[256];
        int len = read(l_sock_server, buffer, sizeof(buffer) - 1);
        if (len <= 0) {
            log_msg(LOG_INFO, "Server disconnected");
            break;
        }

        buffer[len] = '\0';
        buffer[strcspn(buffer, "\r\n")] = 0;
        log_msg(LOG_INFO, "Received from server: %s", buffer);

        // Send OK back to server
        write(l_sock_server, "OK", 2);
        log_msg(LOG_INFO, "Sent OK to server");

        int count = duplicate(buffer);
        if (make_up(buffer) < 3 && count > 1)
        {
           fprintf(file, "%s --(NOT VALIDE - not uppercase - duplicates %d)\n", buffer, count);
        }
        else if (make_up(buffer) < 3 && count ==1)
        {
             fprintf(file, "%s --(NOT VALIDE - not uppercase)\n", buffer);
        }
        else if (make_up(buffer) > 3 && count >1)
        {
 fprintf(file, "%s --(NOT VALIDE -  duplicated %d)\n", buffer, count);
        }
        else 
        {
              fprintf(file, "%s --(VALIDE)\n", buffer);
        }
     
        fflush(file);
    }
    fclose(file);
}
//***************************************************************************

int main( int t_narg, char **t_args )
{

    if ( t_narg <= 2 ) help( t_narg, t_args );

    int l_port = 0;
    char *l_host = nullptr;

    // parsing arguments
    for ( int i = 1; i < t_narg; i++ )
    {
        if ( !strcmp( t_args[ i ], "-d" ) )
            g_debug = LOG_DEBUG;

        if ( !strcmp( t_args[ i ], "-h" ) )
            help( t_narg, t_args );

        if ( *t_args[ i ] != '-' )
        {
            if ( !l_host )
                l_host = t_args[ i ];
            else if ( !l_port )
                l_port = atoi( t_args[ i ] );
        }
    }

    if ( !l_host || !l_port )
    {
        log_msg( LOG_INFO, "Host or port is missing!" );
        help( t_narg, t_args );
        exit( 1 );
    }

    log_msg( LOG_INFO, "Connection to '%s':%d.", l_host, l_port );

    addrinfo l_ai_req, *l_ai_ans;
    bzero( &l_ai_req, sizeof( l_ai_req ) );
    l_ai_req.ai_family = AF_INET;
    l_ai_req.ai_socktype = SOCK_STREAM;

    int l_get_ai = getaddrinfo( l_host, nullptr, &l_ai_req, &l_ai_ans );
    if ( l_get_ai )
    {
        log_msg( LOG_ERROR, "Unknown host name!" );
        exit( 1 );
    }

    sockaddr_in l_cl_addr =  *( sockaddr_in * ) l_ai_ans->ai_addr;
    l_cl_addr.sin_port = htons( l_port );
    freeaddrinfo( l_ai_ans );

    // socket creation
    int l_sock_server = socket( AF_INET, SOCK_STREAM, 0 );
    if ( l_sock_server == -1 )
    {
        log_msg( LOG_ERROR, "Unable to create socket.");
        exit( 1 );
    }

    // connect to server
    if ( connect( l_sock_server, ( sockaddr * ) &l_cl_addr, sizeof( l_cl_addr ) ) < 0 )
    {
        log_msg( LOG_ERROR, "Unable to connect server." );
        exit( 1 );
    }

    uint l_lsa = sizeof( l_cl_addr );
    // my IP
    getsockname( l_sock_server, ( sockaddr * ) &l_cl_addr, &l_lsa );
    log_msg( LOG_INFO, "My IP: '%s'  port: %d",
             inet_ntoa( l_cl_addr.sin_addr ), ntohs( l_cl_addr.sin_port ) );
    // server IP
    getpeername( l_sock_server, ( sockaddr * ) &l_cl_addr, &l_lsa );
    log_msg( LOG_INFO, "Server IP: '%s'  port: %d",
             inet_ntoa( l_cl_addr.sin_addr ), ntohs( l_cl_addr.sin_port ) );

    log_msg( LOG_INFO, "Enter 'close' to close application." );

   if (l_port%2==0)
   {
    producer_com(l_sock_server);
   }
   else
   {
    consumer_com(l_sock_server);
   }

    // close socket
    close( l_sock_server );

    return 0;
  }
