#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <string.h>

#define FIFO_CLIENTE_SERVIDOR "/tmp/cliente_a_servidor"
#define FIFO_SERVIDOR_CLIENTE "/tmp/servidor_a_cliente"
#define TAM_SOLICITUD 2048
#define TAM_RESPUESTA 8192
#define TAM_TEXTO 100

typedef struct {
    int id_cliente;
    char nombre[TAM_TEXTO];
    char ape_paterno[TAM_TEXTO];
    char ape_materno[TAM_TEXTO];
    char rfc[TAM_TEXTO];
    int edad;
    char direccion[TAM_TEXTO];
} Cliente;

typedef struct {
    int numero_habitacion;
} Habitacion;

typedef struct {
    int id_reservacion;
    char fecha_ini[TAM_TEXTO];
    char hora_ini[TAM_TEXTO];
    char fecha_fin[TAM_TEXTO];
    char hora_fin[TAM_TEXTO];
} Reservacion;

typedef struct {
    int id_estancia;
    char fecha_ini[TAM_TEXTO];
    char hora_ini[TAM_TEXTO];
    char fecha_fin[TAM_TEXTO];
    char hora_fin[TAM_TEXTO];
} Estancia;

typedef struct {
    int id_factura;
    int id_servicios;
    int cantidad;
    char estado[TAM_TEXTO];
    char tipo[TAM_TEXTO];
    char fecha[TAM_TEXTO];
} Factura;

static Cliente cliente;
static Habitacion habitacion;
static Reservacion reservacion;
static Estancia estancia;
static Factura factura;

static void limpiar_entrada(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {
    }
}

static int leer_entero(const char *mensaje) {
    int valor;

    printf("%s", mensaje);
    while (scanf("%d", &valor) != 1) {
        printf("Entrada invalida. Intente de nuevo: ");
        limpiar_entrada();
    }
    limpiar_entrada();

    return valor;
}

static void leer_texto(const char *mensaje, char *destino, size_t tamano) {
    printf("%s", mensaje);
    if (fgets(destino, tamano, stdin) == NULL) {
        destino[0] = '\0';
        return;
    }
    destino[strcspn(destino, "\n")] = '\0';
}

static void enviar_solicitud(const char *solicitud) {
    int fd_cliente_servidor;
    int fd_servidor_cliente;
    ssize_t bytes_leidos;
    char respuesta[TAM_RESPUESTA];

    fd_cliente_servidor = open(FIFO_CLIENTE_SERVIDOR, O_WRONLY);
    if (fd_cliente_servidor == -1) {
        perror("No se pudo abrir el FIFO hacia el servidor");
        return;
    }

    if (write(fd_cliente_servidor, solicitud, strlen(solicitud) + 1) == -1) {
        perror("No se pudo enviar la solicitud");
        close(fd_cliente_servidor);
        return;
    }
    close(fd_cliente_servidor);

    fd_servidor_cliente = open(FIFO_SERVIDOR_CLIENTE, O_RDONLY);
    if (fd_servidor_cliente == -1) {
        perror("No se pudo abrir el FIFO de respuesta");
        return;
    }

    bytes_leidos = read(fd_servidor_cliente, respuesta, sizeof(respuesta) - 1);
    if (bytes_leidos == -1) {
        perror("No se pudo leer la respuesta");
        close(fd_servidor_cliente);
        return;
    }

    respuesta[bytes_leidos] = '\0';
    printf("\nRespuesta del servidor:\n%s\n", respuesta);
    close(fd_servidor_cliente);
}

static void pausar(void) {
    printf("\nPresione Enter para continuar...");
    getchar();
}

static void anadir_cliente(void) {
    char solicitud[TAM_SOLICITUD];

    leer_texto("Nombre: ", cliente.nombre, sizeof(cliente.nombre));
    leer_texto("Apellido paterno: ", cliente.ape_paterno, sizeof(cliente.ape_paterno));
    leer_texto("Apellido materno: ", cliente.ape_materno, sizeof(cliente.ape_materno));
    leer_texto("RFC: ", cliente.rfc, sizeof(cliente.rfc));
    cliente.edad = leer_entero("Edad: ");
    leer_texto("Direccion: ", cliente.direccion, sizeof(cliente.direccion));

    snprintf(solicitud, sizeof(solicitud),
             "INSERT INTO Clientes (nombre, ap_paterno, ap_materno, rfc, edad, direccion) "
             "VALUES ('%s', '%s', '%s', '%s', %d, '%s')",
             cliente.nombre, cliente.ape_paterno, cliente.ape_materno,
             cliente.rfc, cliente.edad, cliente.direccion);
    enviar_solicitud(solicitud);
}

static void eliminar_cliente(void) {
    char solicitud[TAM_SOLICITUD];

    cliente.id_cliente = leer_entero("ID del cliente a eliminar: ");
    snprintf(solicitud, sizeof(solicitud), "DELETE FROM Clientes WHERE id_cliente = %d", cliente.id_cliente);
    enviar_solicitud(solicitud);
}

static void actualizar_cliente(void) {
    char solicitud[TAM_SOLICITUD];

    cliente.id_cliente = leer_entero("ID del cliente: ");
    leer_texto("Nuevo nombre: ", cliente.nombre, sizeof(cliente.nombre));
    leer_texto("Nuevo apellido paterno: ", cliente.ape_paterno, sizeof(cliente.ape_paterno));
    leer_texto("Nuevo apellido materno: ", cliente.ape_materno, sizeof(cliente.ape_materno));
    leer_texto("Nuevo RFC: ", cliente.rfc, sizeof(cliente.rfc));
    cliente.edad = leer_entero("Nueva edad: ");
    leer_texto("Nueva direccion: ", cliente.direccion, sizeof(cliente.direccion));

    snprintf(solicitud, sizeof(solicitud),
             "UPDATE Clientes SET nombre = '%s', ap_paterno = '%s', ap_materno = '%s', "
             "rfc = '%s', edad = %d, direccion = '%s' WHERE id_cliente = %d",
             cliente.nombre, cliente.ape_paterno, cliente.ape_materno,
             cliente.rfc, cliente.edad, cliente.direccion, cliente.id_cliente);
    enviar_solicitud(solicitud);
}

static void mostrar_clientes(void) {
    enviar_solicitud("SELECT * FROM Clientes ORDER BY id_cliente");
}

static void guardar_reservacion(void) {
    char solicitud[TAM_SOLICITUD];

    cliente.id_cliente = leer_entero("ID del cliente: ");
    leer_texto("Fecha de llegada (AAAA-MM-DD): ", reservacion.fecha_ini, sizeof(reservacion.fecha_ini));
    leer_texto("Hora de llegada (HH:MM): ", reservacion.hora_ini, sizeof(reservacion.hora_ini));
    leer_texto("Fecha de salida/cancelacion (AAAA-MM-DD): ", reservacion.fecha_fin, sizeof(reservacion.fecha_fin));
    leer_texto("Hora de salida/cancelacion (HH:MM): ", reservacion.hora_fin, sizeof(reservacion.hora_fin));
    habitacion.numero_habitacion = leer_entero("Numero de habitacion: ");

    snprintf(solicitud, sizeof(solicitud),
             "INSERT INTO Reservacion (id_cliente, fecha_llegada, hora_llegada, fecha_cancelacion, "
             "hora_cancelacion, numero_habitacion) VALUES (%d, '%s', '%s', '%s', '%s', %d)",
             cliente.id_cliente, reservacion.fecha_ini, reservacion.hora_ini,
             reservacion.fecha_fin, reservacion.hora_fin, habitacion.numero_habitacion);
    enviar_solicitud(solicitud);
}

static void eliminar_reservacion(void) {
    char solicitud[TAM_SOLICITUD];

    reservacion.id_reservacion = leer_entero("ID de la reservacion a eliminar: ");
    snprintf(solicitud, sizeof(solicitud), "DELETE FROM Reservacion WHERE id_reservacion = %d",
             reservacion.id_reservacion);
    enviar_solicitud(solicitud);
}

static void consultar_reservaciones(void) {
    enviar_solicitud("SELECT * FROM Reservacion ORDER BY id_reservacion");
}

static void modificar_reservacion(void) {
    char solicitud[TAM_SOLICITUD];

    reservacion.id_reservacion = leer_entero("ID de la reservacion: ");
    cliente.id_cliente = leer_entero("ID del cliente: ");
    leer_texto("Fecha de llegada (AAAA-MM-DD): ", reservacion.fecha_ini, sizeof(reservacion.fecha_ini));
    leer_texto("Hora de llegada (HH:MM): ", reservacion.hora_ini, sizeof(reservacion.hora_ini));
    leer_texto("Fecha de salida/cancelacion (AAAA-MM-DD): ", reservacion.fecha_fin, sizeof(reservacion.fecha_fin));
    leer_texto("Hora de salida/cancelacion (HH:MM): ", reservacion.hora_fin, sizeof(reservacion.hora_fin));
    habitacion.numero_habitacion = leer_entero("Numero de habitacion: ");

    snprintf(solicitud, sizeof(solicitud),
             "UPDATE Reservacion SET id_cliente = %d, fecha_llegada = '%s', hora_llegada = '%s', "
             "fecha_cancelacion = '%s', hora_cancelacion = '%s', numero_habitacion = %d "
             "WHERE id_reservacion = %d",
             cliente.id_cliente, reservacion.fecha_ini, reservacion.hora_ini,
             reservacion.fecha_fin, reservacion.hora_fin, habitacion.numero_habitacion,
             reservacion.id_reservacion);
    enviar_solicitud(solicitud);
}

static void guardar_estancia(void) {
    char solicitud[TAM_SOLICITUD];

    reservacion.id_reservacion = leer_entero("ID de la reservacion: ");
    cliente.id_cliente = leer_entero("ID del cliente: ");
    leer_texto("Fecha de llegada (AAAA-MM-DD): ", estancia.fecha_ini, sizeof(estancia.fecha_ini));
    leer_texto("Hora de llegada (HH:MM): ", estancia.hora_ini, sizeof(estancia.hora_ini));
    leer_texto("Fecha de salida (AAAA-MM-DD): ", estancia.fecha_fin, sizeof(estancia.fecha_fin));
    leer_texto("Hora de salida (HH:MM): ", estancia.hora_fin, sizeof(estancia.hora_fin));
    habitacion.numero_habitacion = leer_entero("Numero de habitacion: ");

    snprintf(solicitud, sizeof(solicitud),
             "INSERT INTO Estancia (id_reservacion, id_cliente, fecha_llegada, hora_llegada, "
             "fecha_salida, hora_salida, numero_habitacion) VALUES (%d, %d, '%s', '%s', '%s', '%s', %d)",
             reservacion.id_reservacion, cliente.id_cliente, estancia.fecha_ini, estancia.hora_ini,
             estancia.fecha_fin, estancia.hora_fin, habitacion.numero_habitacion);
    enviar_solicitud(solicitud);
}

static void eliminar_estancia(void) {
    char solicitud[TAM_SOLICITUD];

    estancia.id_estancia = leer_entero("ID de la estancia a eliminar: ");
    snprintf(solicitud, sizeof(solicitud), "DELETE FROM Estancia WHERE id_estancia = %d", estancia.id_estancia);
    enviar_solicitud(solicitud);
}

static void consultar_estancias(void) {
    enviar_solicitud("SELECT * FROM Estancia ORDER BY id_estancia");
}

static void modificar_estancia(void) {
    char solicitud[TAM_SOLICITUD];

    estancia.id_estancia = leer_entero("ID de la estancia: ");
    cliente.id_cliente = leer_entero("ID del cliente: ");
    leer_texto("Fecha de llegada (AAAA-MM-DD): ", estancia.fecha_ini, sizeof(estancia.fecha_ini));
    leer_texto("Hora de llegada (HH:MM): ", estancia.hora_ini, sizeof(estancia.hora_ini));
    leer_texto("Fecha de salida (AAAA-MM-DD): ", estancia.fecha_fin, sizeof(estancia.fecha_fin));
    leer_texto("Hora de salida (HH:MM): ", estancia.hora_fin, sizeof(estancia.hora_fin));
    habitacion.numero_habitacion = leer_entero("Numero de habitacion: ");

    snprintf(solicitud, sizeof(solicitud),
             "UPDATE Estancia SET id_cliente = %d, fecha_llegada = '%s', hora_llegada = '%s', "
             "fecha_salida = '%s', hora_salida = '%s', numero_habitacion = %d WHERE id_estancia = %d",
             cliente.id_cliente, estancia.fecha_ini, estancia.hora_ini, estancia.fecha_fin,
             estancia.hora_fin, habitacion.numero_habitacion, estancia.id_estancia);
    enviar_solicitud(solicitud);
}

static void guardar_facturacion(void) {
    char solicitud[TAM_SOLICITUD];

    factura.id_servicios = leer_entero("ID del servicio: ");
    habitacion.numero_habitacion = leer_entero("Numero de habitacion: ");
    leer_texto("Estado: ", factura.estado, sizeof(factura.estado));
    factura.cantidad = leer_entero("Cantidad: ");
    leer_texto("Tipo: ", factura.tipo, sizeof(factura.tipo));
    leer_texto("Fecha (AAAA-MM-DD): ", factura.fecha, sizeof(factura.fecha));

    snprintf(solicitud, sizeof(solicitud),
             "INSERT INTO Factura (id_servicios, numero_habitacion, estado, cantidad, tipo, fecha) "
             "VALUES (%d, %d, '%s', %d, '%s', '%s')",
             factura.id_servicios, habitacion.numero_habitacion, factura.estado,
             factura.cantidad, factura.tipo, factura.fecha);
    enviar_solicitud(solicitud);
}

static void eliminar_facturacion(void) {
    char solicitud[TAM_SOLICITUD];

    factura.id_factura = leer_entero("ID de la factura a eliminar: ");
    snprintf(solicitud, sizeof(solicitud), "DELETE FROM Factura WHERE id_factura = %d", factura.id_factura);
    enviar_solicitud(solicitud);
}

static void modificar_facturacion(void) {
    char solicitud[TAM_SOLICITUD];

    factura.id_factura = leer_entero("ID de la factura: ");
    factura.id_servicios = leer_entero("ID del servicio: ");
    habitacion.numero_habitacion = leer_entero("Numero de habitacion: ");
    leer_texto("Estado: ", factura.estado, sizeof(factura.estado));
    factura.cantidad = leer_entero("Cantidad: ");
    leer_texto("Tipo: ", factura.tipo, sizeof(factura.tipo));
    leer_texto("Fecha (AAAA-MM-DD): ", factura.fecha, sizeof(factura.fecha));

    snprintf(solicitud, sizeof(solicitud),
             "UPDATE Factura SET id_servicios = %d, numero_habitacion = %d, estado = '%s', "
             "cantidad = %d, tipo = '%s', fecha = '%s' WHERE id_factura = %d",
             factura.id_servicios, habitacion.numero_habitacion, factura.estado,
             factura.cantidad, factura.tipo, factura.fecha, factura.id_factura);
    enviar_solicitud(solicitud);
}

static void consultar_facturacion(void) {
    enviar_solicitud("SELECT * FROM Factura ORDER BY id_factura");
}

static void mostrar_encabezado(void) {
    system("clear");
    printf("\n\t============================================================\n");
    printf("\t                    BIENVENIDO AL HOTEL\n");
    printf("\t============================================================\n");
}

static void menu_clientes(void) {
    int opcion;

    do {
        mostrar_encabezado();
        printf("\t1. Dar de alta cliente\n");
        printf("\t2. Dar de baja cliente\n");
        printf("\t3. Modificar cliente\n");
        printf("\t4. Mostrar clientes\n");
        printf("\t5. Regresar\n");
        opcion = leer_entero("\tSeleccione una opcion: ");

        switch (opcion) {
            case 1: anadir_cliente(); break;
            case 2: eliminar_cliente(); break;
            case 3: actualizar_cliente(); break;
            case 4: mostrar_clientes(); break;
            case 5: break;
            default: printf("\nOpcion no valida\n"); break;
        }
        if (opcion != 5) {
            pausar();
        }
    } while (opcion != 5);
}

static void menu_reservaciones(void) {
    int opcion;

    do {
        mostrar_encabezado();
        printf("\t1. Agendar nueva reservacion\n");
        printf("\t2. Eliminar reservacion\n");
        printf("\t3. Modificar reservacion\n");
        printf("\t4. Ver reservaciones\n");
        printf("\t5. Regresar\n");
        opcion = leer_entero("\tSeleccione una opcion: ");

        switch (opcion) {
            case 1: guardar_reservacion(); break;
            case 2: eliminar_reservacion(); break;
            case 3: modificar_reservacion(); break;
            case 4: consultar_reservaciones(); break;
            case 5: break;
            default: printf("\nOpcion no valida\n"); break;
        }
        if (opcion != 5) {
            pausar();
        }
    } while (opcion != 5);
}

static void menu_estancias(void) {
    int opcion;

    do {
        mostrar_encabezado();
        printf("\t1. Guardar estancia\n");
        printf("\t2. Eliminar estancia\n");
        printf("\t3. Modificar estancia\n");
        printf("\t4. Ver estancias\n");
        printf("\t5. Regresar\n");
        opcion = leer_entero("\tSeleccione una opcion: ");

        switch (opcion) {
            case 1: guardar_estancia(); break;
            case 2: eliminar_estancia(); break;
            case 3: modificar_estancia(); break;
            case 4: consultar_estancias(); break;
            case 5: break;
            default: printf("\nOpcion no valida\n"); break;
        }
        if (opcion != 5) {
            pausar();
        }
    } while (opcion != 5);
}

static void menu_facturacion(void) {
    int opcion;

    do {
        mostrar_encabezado();
        printf("\t1. Nueva facturacion\n");
        printf("\t2. Eliminar facturacion\n");
        printf("\t3. Modificar facturacion\n");
        printf("\t4. Ver facturacion\n");
        printf("\t5. Regresar\n");
        opcion = leer_entero("\tSeleccione una opcion: ");

        switch (opcion) {
            case 1: guardar_facturacion(); break;
            case 2: eliminar_facturacion(); break;
            case 3: modificar_facturacion(); break;
            case 4: consultar_facturacion(); break;
            case 5: break;
            default: printf("\nOpcion no valida\n"); break;
        }
        if (opcion != 5) {
            pausar();
        }
    } while (opcion != 5);
}

int main(void) {
    int opcion;

    do {
        mostrar_encabezado();
        printf("\t1. Clientes\n");
        printf("\t2. Reservaciones\n");
        printf("\t3. Estancias\n");
        printf("\t4. Facturaciones\n");
        printf("\t5. Salir\n");
        opcion = leer_entero("\tSeleccione una opcion: ");

        switch (opcion) {
            case 1: menu_clientes(); break;
            case 2: menu_reservaciones(); break;
            case 3: menu_estancias(); break;
            case 4: menu_facturacion(); break;
            case 5: printf("\nSaliendo del programa...\n"); break;
            default: printf("\nOpcion no valida\n"); pausar(); break;
        }
    } while (opcion != 5);

    return 0;
}
