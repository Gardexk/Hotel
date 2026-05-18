CREATE DATABASE Hotel;

\c Hotel

CREATE TABLE Clientes (
    id_cliente SERIAL PRIMARY KEY,
    nombre VARCHAR(100) NOT NULL,
    ap_paterno VARCHAR(100) NOT NULL,
    ap_materno VARCHAR(100) NOT NULL,
    rfc VARCHAR(20) NOT NULL,
    edad INTEGER NOT NULL CHECK (edad > 0),
    direccion VARCHAR(150) NOT NULL
);

CREATE TABLE Habitacion (
    numero_habitacion INTEGER PRIMARY KEY,
    tipo_habitacion VARCHAR(50) NOT NULL,
    precio_habitacion NUMERIC(10, 2) NOT NULL CHECK (precio_habitacion >= 0)
);

CREATE TABLE Servicios (
    id_servicios SERIAL PRIMARY KEY,
    nombre_servicios VARCHAR(100) NOT NULL,
    descripcion VARCHAR(200) NOT NULL,
    precio NUMERIC(10, 2) NOT NULL CHECK (precio >= 0),
    iva NUMERIC(5, 2) NOT NULL CHECK (iva >= 0),
    fecha DATE NOT NULL
);

CREATE TABLE Reservacion (
    id_reservacion SERIAL PRIMARY KEY,
    id_cliente INTEGER NOT NULL REFERENCES Clientes(id_cliente) ON DELETE CASCADE,
    fecha_llegada DATE NOT NULL,
    hora_llegada TIME NOT NULL,
    fecha_cancelacion DATE NOT NULL,
    hora_cancelacion TIME NOT NULL,
    numero_habitacion INTEGER NOT NULL REFERENCES Habitacion(numero_habitacion)
);

CREATE TABLE Estancia (
    id_estancia SERIAL PRIMARY KEY,
    id_reservacion INTEGER REFERENCES Reservacion(id_reservacion) ON DELETE SET NULL,
    id_cliente INTEGER NOT NULL REFERENCES Clientes(id_cliente) ON DELETE CASCADE,
    fecha_llegada DATE NOT NULL,
    hora_llegada TIME NOT NULL,
    fecha_salida DATE NOT NULL,
    hora_salida TIME NOT NULL,
    numero_habitacion INTEGER NOT NULL REFERENCES Habitacion(numero_habitacion)
);

CREATE TABLE Pago (
    id_pago SERIAL PRIMARY KEY,
    metodo_pago VARCHAR(50) NOT NULL,
    fecha_pago DATE NOT NULL,
    hora_pago TIME NOT NULL
);

CREATE TABLE Factura (
    id_factura SERIAL PRIMARY KEY,
    id_servicios INTEGER NOT NULL REFERENCES Servicios(id_servicios),
    numero_habitacion INTEGER NOT NULL REFERENCES Habitacion(numero_habitacion),
    estado VARCHAR(50) NOT NULL,
    cantidad INTEGER NOT NULL CHECK (cantidad > 0),
    tipo VARCHAR(50) NOT NULL,
    fecha DATE NOT NULL
);

INSERT INTO Habitacion (numero_habitacion, tipo_habitacion, precio_habitacion) VALUES
(101, 'Sencilla', 800.00),
(102, 'Doble', 1200.00),
(201, 'Suite', 2200.00);

INSERT INTO Servicios (nombre_servicios, descripcion, precio, iva, fecha) VALUES
('Restaurante', 'Consumo de alimentos', 300.00, 16.00, CURRENT_DATE),
('Lavanderia', 'Servicio de lavado', 150.00, 16.00, CURRENT_DATE),
('Spa', 'Servicio de relajacion', 600.00, 16.00, CURRENT_DATE);
