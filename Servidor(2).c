#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <string.h>
#include <strings.h>
#include <errno.h>
#include <sys/stat.h>
#include <libpq-fe.h>

#define FIFO_CLIENTE_SERVIDOR "/tmp/cliente_a_servidor"
#define FIFO_SERVIDOR_CLIENTE "/tmp/servidor_a_cliente"
#define TAM_SOLICITUD 2048
#define TAM_RESPUESTA 8192

static const char *obtener_conninfo(void) {
    const char *conninfo = getenv("HOTEL_CONNINFO");
    if (conninfo != NULL && conninfo[0] != '\0') {
        return conninfo;
    }
    return "host=localhost port=5432 dbname=Hotel user=postgres password=password";
}

static int crear_fifo(const char *ruta) {
    if (mkfifo(ruta, 0666) == -1 && errno != EEXIST) {
        perror(ruta);
        return 0;
    }
    return 1;
}

static int iniciar_fifos(void) {
    return crear_fifo(FIFO_CLIENTE_SERVIDOR) && crear_fifo(FIFO_SERVIDOR_CLIENTE);
}

static int es_consulta_select(const char *sql) {
    while (*sql == ' ' || *sql == '\t' || *sql == '\n' || *sql == '\r') {
        sql++;
    }
    return strncasecmp(sql, "SELECT", 6) == 0;
}

static void agregar_texto(char *destino, size_t tamano, const char *texto) {
    size_t usado = strlen(destino);
    size_t libre = tamano - usado - 1;

    if (libre > 0) {
        strncat(destino, texto, libre);
    }
}

static void formatear_resultado(PGresult *res, char *respuesta, size_t tamano) {
    int filas = PQntuples(res);
    int columnas = PQnfields(res);

    respuesta[0] = '\0';

    for (int col = 0; col < columnas; col++) {
        agregar_texto(respuesta, tamano, PQfname(res, col));
        agregar_texto(respuesta, tamano, col == columnas - 1 ? "\n" : "\t");
    }

    for (int fila = 0; fila < filas; fila++) {
        for (int col = 0; col < columnas; col++) {
            agregar_texto(respuesta, tamano, PQgetvalue(res, fila, col));
            agregar_texto(respuesta, tamano, col == columnas - 1 ? "\n" : "\t");
        }
    }

    if (filas == 0) {
        agregar_texto(respuesta, tamano, "Sin registros.\n");
    }
}

static void ejecutar_sql(const char *solicitud, char *respuesta, size_t tamano) {
    PGconn *conn = PQconnectdb(obtener_conninfo());
    PGresult *res;
    ExecStatusType estado;

    if (conn == NULL) {
        snprintf(respuesta, tamano, "Error de memoria al crear la conexion con PostgreSQL");
        return;
    }

    if (PQstatus(conn) != CONNECTION_OK) {
        snprintf(respuesta, tamano, "Error al conectar con PostgreSQL: %s", PQerrorMessage(conn));
        PQfinish(conn);
        return;
    }

    res = PQexec(conn, solicitud);
    if (res == NULL) {
        snprintf(respuesta, tamano, "Error al ejecutar SQL: %s", PQerrorMessage(conn));
        PQfinish(conn);
        return;
    }

    estado = PQresultStatus(res);

    if (es_consulta_select(solicitud)) {
        if (estado == PGRES_TUPLES_OK) {
            formatear_resultado(res, respuesta, tamano);
        } else {
            snprintf(respuesta, tamano, "Error al ejecutar SELECT: %s", PQerrorMessage(conn));
        }
    } else {
        if (estado == PGRES_COMMAND_OK) {
            snprintf(respuesta, tamano, "Operacion realizada correctamente. Filas afectadas: %s",
                     PQcmdTuples(res)[0] == '\0' ? "0" : PQcmdTuples(res));
        } else {
            snprintf(respuesta, tamano, "Error al ejecutar SQL: %s", PQerrorMessage(conn));
        }
    }

    PQclear(res);
    PQfinish(conn);
}

static int leer_solicitud(char *solicitud, size_t tamano) {
    int fd = open(FIFO_CLIENTE_SERVIDOR, O_RDONLY);
    ssize_t bytes_leidos;

    if (fd == -1) {
        perror("No se pudo abrir el FIFO de entrada");
        return 0;
    }

    bytes_leidos = read(fd, solicitud, tamano - 1);
    close(fd);

    if (bytes_leidos <= 0) {
        return 0;
    }

    solicitud[bytes_leidos] = '\0';
    return 1;
}

static void enviar_respuesta(const char *respuesta) {
    int fd = open(FIFO_SERVIDOR_CLIENTE, O_WRONLY);

    if (fd == -1) {
        perror("No se pudo abrir el FIFO de salida");
        return;
    }

    if (write(fd, respuesta, strlen(respuesta) + 1) == -1) {
        perror("No se pudo enviar la respuesta");
    }
    close(fd);
}

int main(void) {
    char solicitud[TAM_SOLICITUD];
    char respuesta[TAM_RESPUESTA];

    if (!iniciar_fifos()) {
        return EXIT_FAILURE;
    }

    printf("Servidor del hotel iniciado.\n");
    printf("FIFOs: %s y %s\n", FIFO_CLIENTE_SERVIDOR, FIFO_SERVIDOR_CLIENTE);
    printf("Esperando solicitudes del cliente...\n");

    while (1) {
        if (!leer_solicitud(solicitud, sizeof(solicitud))) {
            continue;
        }

        printf("\nSolicitud recibida:\n%s\n", solicitud);
        ejecutar_sql(solicitud, respuesta, sizeof(respuesta));
        enviar_respuesta(respuesta);
    }

    return EXIT_SUCCESS;
}
