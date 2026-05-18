# Proyecto Hotel Cliente/Servidor

Proyecto en C para Linux que usa FIFOs como mecanismo de comunicacion entre un cliente de consola y un servidor. El servidor recibe solicitudes SQL por `/tmp/cliente_a_servidor`, las ejecuta en PostgreSQL y responde por `/tmp/servidor_a_cliente`.

## Requisitos

- Linux o WSL
- GCC
- PostgreSQL
- Libreria de desarrollo de PostgreSQL (`libpq-dev` en Debian/Ubuntu)
- `make`

## Base de datos

Entrar a PostgreSQL con un usuario que pueda crear bases de datos:

```bash
psql -U postgres
```

Ejecutar el script principal:

```sql
\i Hotel.sql
```

Opcionalmente cargar el procedimiento almacenado:

```sql
\i plhotel.sql
```

El script crea datos iniciales para habitaciones y servicios, necesarios para registrar reservaciones, estancias y facturas.

## Compilacion

```bash
make
```

Esto genera dos ejecutables:

- `servidor`
- `cliente`

Si `pg_config` no esta disponible, instala las cabeceras de PostgreSQL o compila indicando la ruta manualmente.

## Ejecucion

Primero inicia el servidor en una terminal:

```bash
./servidor
```

Despues inicia el cliente en otra terminal:

```bash
./cliente
```

Por defecto el servidor usa esta conexion:

```text
host=localhost port=5432 dbname=Hotel user=postgres password=password
```

Puedes cambiarla sin editar el codigo usando la variable `HOTEL_CONNINFO`:

```bash
export HOTEL_CONNINFO="host=localhost port=5432 dbname=Hotel user=postgres password=tu_password"
./servidor
```

## Limpieza

```bash
make clean
rm -f /tmp/cliente_a_servidor /tmp/servidor_a_cliente
```

## Notas

El cliente conserva la idea original del proyecto: construir solicitudes desde menus y enviarlas al servidor por FIFO. El servidor queda como proceso dedicado que espera solicitudes, ejecuta SQL con libpq y devuelve una respuesta formateada.
