\c Hotel

CREATE OR REPLACE PROCEDURE AgendarReservacion(
    IN vcliente INTEGER,
    IN vhabitacion INTEGER,
    IN vfecha_llegada DATE,
    IN vhora_llegada TIME,
    IN vfecha_cancelacion DATE,
    IN vhora_cancelacion TIME,
    INOUT pres INTEGER
)
LANGUAGE plpgsql
AS $$
DECLARE
    reservaciones_activas INTEGER;
BEGIN
    SELECT COUNT(*)
    INTO reservaciones_activas
    FROM Reservacion
    WHERE id_cliente = vcliente
      AND fecha_llegada >= CURRENT_DATE;

    IF reservaciones_activas >= 2 THEN
        pres := 0;
        RETURN;
    END IF;

    INSERT INTO Reservacion (
        id_cliente,
        fecha_llegada,
        hora_llegada,
        fecha_cancelacion,
        hora_cancelacion,
        numero_habitacion
    ) VALUES (
        vcliente,
        vfecha_llegada,
        vhora_llegada,
        vfecha_cancelacion,
        vhora_cancelacion,
        vhabitacion
    );

    pres := 1;
END;
$$;
