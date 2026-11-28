# Red Ciberfísica de Micro-Nodos para el Monitoreo Ambiental, la Comunicación de Emergencia y la Equidad Tecnológica en Guatemala

Jared Hernan Ruiz Anleu *Ingeniería en Electrónica y Telecomunicaciones Universidad Rafael Landívar Ciudad de Guatemala, Guatemala* Ruizjared0011@gmail.com

Kevin Joel Atz Amaya *Ingeniería en Electrónica y Telecomunicaciones Universidad Rafael Landívar Ciudad de Guatemala, Guatemala* kevinjoelatzamaya@gmail.com

Boris Aguilar *Ingeniería en Electrónica y Telecomunicaciones Universidad Rafael Landívar Ciudad de Guatemala, Guatemala* Aguilarboris06@gmail.com

*Resumen—Este artículo presenta el diseño y la viabilidad de una red ciberfísica descentralizada de micro-nodos, denominados semillas, orientada a resolver tres problemas críticos de Guatemala: la escasa cobertura de monitoreo ambiental, la falta de datos públicos sobre la calidad del agua y de la electricidad, y el aislamiento tecnológico de comunidades rurales y universitarias. Cada semilla integra sensores de temperatura, humedad, vibración, gases y parámetros eléctricos, con una progresión definida hacia instrumentación certificada en fases posteriores. La arquitectura propuesta sigue un modelo Edge-Fog-Cloud escalable en tres fases: un prototipo funcional con ESP32 y FreeRTOS, validado experimentalmente, una expansión rural con LoRaWAN y, finalmente, un despliegue industrial con componentes certificados. Como caso piloto se plantea la implementación en la Universidad Rafael Landívar (URL), donde la red dotaría a los estudiantes de conectividad resiliente y datos ambientales en tiempo real. Se presentan resultados de una red piloto de cuatro nodos desplegada en dos escenarios reales, con tasas de entrega de paquetes entre 62.5 % y 89.1 % sobre trayectos de hasta 241 m y tres saltos, y un costo verificado de Q231.75 por nodo. El modelo de negocio contempla la comercialización de estos datos a entidades privadas y gubernamentales, estableciendo un precedente de equidad tecnológica y soberanía de la información.*

*Palabras clave*—IoT, LoRaWAN, ESP32, monitoreo ambiental, red mesh, Edge Computing, PDR, enrutamiento multi-salto, Guatemala

# I. INTRODUCCIÓN

Guatemala enfrenta una vulnerabilidad estructural importante: la toma de decisiones en salud pública, gestión de riesgos y planificación urbana depende casi exclusivamente de estimaciones globales o datos regionales, cuando en realidad lo que se necesita es información precisa y localizada. El país no cuenta con una red densa de monitoreo ambiental; los pocos sensores desplegados ofrecen aproximaciones que en la práctica resultan insuficientes para tomar decisiones concretas.

La situación del agua potable es especialmente crítica. La Encuesta Nacional de Desarrollo en Salud (ENDESA) 2025 determinó que el 52 % de la población consume agua procedente de fuentes contaminadas con Escherichia coli, indicador microbiológico de contaminación fecal reciente. La proporción asciende al 71 % en el área rural y supera el 80 % en departamentos como Huehuetenango [1]. Sin telemetría constante, es imposible identificar qué sectores o tuberías específicas están comprometidos, lo que expone a las familias dentro de sus propios hogares. A esto se suma la deficiencia de la infraestructura eléctrica: municipios como Mixco, Chinautla y Villa Nueva experimentan apagones frecuentes y picos de voltaje que dañan electrodomésticos sin que exista una responsabilidad institucional clara.

Adicionalmente, muchas comunidades del interior del país viven aisladas digitalmente, sin acceso a internet, lo que profundiza su vulnerabilidad. Incluso el MARN, a través de redes de sensores de bajo costo instaladas por terceros (por ejemplo, ECOQUIMSA), depende de estaciones alojadas externamente para obtener datos de calidad del aire [2], lo que evidencia que esta información existe pero no es de acceso público ni está disponible con la granularidad geográfica necesaria.

Ante este panorama, el presente artículo propone el despliegue de una red ciberfísica de micro-nodos basada en una arquitectura Mesh a gran escala, cuyo objetivo es devolver visibilidad a las comunidades: certezas medibles, no solo estimaciones. El proyecto se estructura en tres fases progresivas de desarrollo, desde un prototipo funcional

hasta un sistema de grado industrial con peso probatorio legal.

Como punto de partida y caso de uso concreto, se propone implementar esta red dentro del campus de la Universidad Rafael Landívar (URL), donde las semillas no solo monitorearían el ambiente, sino que también formarían una red de comunicación resiliente para los estudiantes, independiente del internet comercial. Este piloto universitario serviría como plataforma de investigación, escalable posteriormente a nivel nacional.

## II. FASE I: PROTOTIPO Y ARQUITECTURA BASE

#### *A. Arquitectura Edge-Fog y Selección de Hardware*

El objetivo de la primera fase es demostrar la viabilidad de una arquitectura Edge-Fog [3]. Se busca verificar que un microcontrolador de bajo costo puede ejecutar múltiples procesos simultáneamente y transmitir datos sin depender de una conexión a internet.

El hardware central seleccionado es el microcontrolador ESP32. En plataformas más básicas, el problema del «código bloqueante» es una limitación constante: cuando un sensor toma una lectura, detiene por completo la ejecución del programa e impide que el nodo realice otras tareas al mismo tiempo. El ESP32 resuelve esta situación gracias a su arquitectura de doble núcleo [4].

Al implementar FreeRTOS (sistema operativo en tiempo real), la carga de trabajo se divide entre ambos núcleos: el Núcleo 1 se dedica exclusivamente a leer los sensores y procesar los datos, mientras que el Núcleo 0 gestiona las telecomunicaciones sin interrupción. Para la calidad del aire, el diseño contempla el sensor láser PMS5003 para medir material particulado PM2.5 y PM10 [5]. En el prototipo construido no fue posible incorporarlo por indisponibilidad en el mercado local dentro del plazo del proyecto, por lo que se empleó un sensor de gases MQ-135 como indicador auxiliar. Debe señalarse que ambos miden magnitudes físicas distintas: el MQ-135 responde a gases y no a material particulado, de modo que la medición de PM2.5/PM10 queda pendiente para la Fase II.

## *B. Comunicación entre Nodos y Capa de Usuario*

Para la comunicación por radio entre semillas se emplean módulos nRF24L01+PA+LNA, cuyo amplificador integrado permite enlaces de centenas de metros. En las pruebas de campo descritas en la Sección V se verificaron enlaces individuales de hasta 123.52 m y trayectos multisalto de 241.64 m en entornos con arbolado y edificaciones, operando en la banda de 2.4 GHz. El prototipo incorpora un acelerómetro MPU-6050 para detectar vibraciones estructurales. Los sensores de la serie DFRobot Gravity previstos para parámetros del agua no pudieron adquirirse dentro del plazo del proyecto y se incorporarán en la Fase II.

En el nivel de usuario (capa Fog), la red es accesible de forma local mediante un punto de acceso Wi-Fi que cada nodo levanta de forma autónoma, sin requerir internet comercial ni la instalación de aplicación alguna: basta un navegador web. Aquí se introduce ESP-Claw, un framework de Inteligencia Artificial en el borde que permite a un administrador configurar el nodo desde una aplicación móvil mediante lenguaje natural [6]. ESP-Claw traduce esas instrucciones a scripts ligeros en Lua, habilitando la definición dinámica de alarmas y automatizaciones sin reescribir el firmware. Toda la configuración se almacena en la memoria no volátil del nodo para su operación autónoma.

## *C. Red Universitaria como Caso Piloto (URL)*

Un elemento diferenciador clave de esta propuesta es su aplicación como red interna dentro del campus de la URL. Cada semilla instalada actuaría como nodo de una red mesh que, además del monitoreo ambiental, proporcionaría conectividad a los estudiantes. Al tratarse de una malla de canal único, una mayor densidad de semillas no incrementa el ancho de banda agregado —todos los nodos comparten el mismo medio y compiten por él— sino que aporta redundancia de rutas y cobertura. El beneficio de la densidad es, por tanto, la tolerancia a fallos y no el rendimiento. Esto garantizaría que siempre exista al menos un nodo activo que mantenga la red operativa.

Se propone la creación de un taller universitario donde los propios estudiantes ensamblen los kits de las semillas, convirtiendo el proyecto en una herramienta de aprendizaje práctico. Cada kit incluiría: una placa ESP32, sensores básicos (aire, agua, vibración, UV, electricidad), un módulo de radio nRF24L01 y una batería con un panel solar pequeño para mayor autonomía.

#### III. FASE II: RED DE EMERGENCIA, ESCALABILIDAD Y NUBE

# *A. Migración a LoRaWAN para Cobertura Rural*

En exteriores y zonas rurales, las señales de 2.4 GHz sufren una alta pérdida de trayectoria en el espacio libre (FSPL) ante obstáculos físicos como árboles o cerros. Por ello, la segunda fase migra las comunicaciones a LoRaWAN, operando en la banda sub-GHz bajo el plan de canales AU915 (902-928 MHz). Cabe señalar que el uso de este espectro está legalmente permitido en Guatemala bajo la figura de Red Inalámbrica de Área Amplia de Baja Potencia (RIABAP), conforme a la normativa de la Superintendencia de Telecomunicaciones (SIT) [7], [8].

La topología madura en esta fase con una jerarquía de tres niveles:

**Semillas (capa Edge):** operan de forma completamente autónoma sin conexión a internet. Funcionan como registradores de datos locales. Ante un desastre natural que interrumpa las comunicaciones, no se pierde información: se almacena internamente y se transmite en ráfaga una vez restablecida la red.

**Gateway (nodo pasarela):** es el único nodo con acceso real a internet. Recibe la telemetría de toda la red mesh y la sube a la nube mediante el protocolo de mensajería MQTT [9], ligero y eficiente para este tipo de aplicación.

**Nube (AWS IoT Core):** centraliza todos los datos en servidores de Amazon Web Services, donde se construyen bases de datos robustas (Data Lakes). Esto habilita el desarrollo de APIs de datos hiper-locales que pueden ofrecerse a empresas privadas y entidades gubernamentales, asegurando la viabilidad económica del proyecto.

## *C. Modelo de Negocio: el Valor del Dato Local*

Un aspecto que distingue esta propuesta de otros sistemas de monitoreo es quién posee los datos. Actualmente, el MARN y otras instituciones dependen de redes de sensores de terceros para obtener datos de calidad del aire y condiciones ambientales. Sin embargo, esta información no es pública ni está disponible con resolución geográfica precisa. Nuestra red, compuesta por semillas en ubicaciones exactas y no en zonas aproximadas, generaría datos de mayor precisión que podrían venderse como servicio a:

- Aseguradoras y constructoras (calidad eléctrica, sismicidad).
- Municipalidades y ministerios (calidad del agua y del aire por zona).
- Empresas agrícolas e inmobiliarias (índice UV, temperatura, humedad).
- Centros de investigación y universidades (datos históricos calibrados).

#### IV. FASE III: DESPLIEGUE INDUSTRIAL Y AUDITORÍA LEGAL

# *A. Hardware de Grado Industrial*

En la fase final, los microcontroladores de prototipo se sustituyen por PLCs de Industrial Shields o transceptores STM32WL, que integran la tecnología LoRa directamente en el silicio y están diseñados para soportar condiciones climáticas extremas en exteriores. Esto asegura una vida útil mucho mayor y reduce los costos de mantenimiento a largo plazo.

## *B. Metrología Certificada y Marco Legal*

Para que los datos tengan peso probatorio ante entidades gubernamentales, los sensores de bajo costo se reemplazan por equipos certificados. La Tabla I presenta una comparación de los principales sensores propuestos para esta fase:

| Parámetro | Sensor | Norma | Precisión | Costo |
|---|---|---|---|---|
| | | | ±10% | ~\$45 |
| | | | ±0.002 pH | ~\$80 |
| | | | ±0.11% | ~\$120 |
| Índice UV | ML8511 / | | | |
| | | ISO 17166 | ±5% | ~\$8 |
| | | IEEE 1451 | ±0.1 mg | ~\$25 |

*Tabla I. Sensores propuestos, normas aplicables y costos estimados.*

Para la calidad del aire, el transductor Sensirion SPS30 cumple con las normas MCERTS e ISO 21501-4 [10]. Para el agua, las sondas Atlas Scientific con circuitos EZO ofrecen aislamiento galvánico y la turbidez se analiza bajo la norma ISO 7027, lo que habilita alertas fundamentadas en la norma guatemalteca COGUANOR NTG 29001 [11]

En el ámbito eléctrico se integran analizadores de red con bus Modbus RTU, certificados bajo IEC 62053-22 Clase 0.1S [12], que permiten medir el Voltaje RMS y la Distorsión Armónica Total (THD) con una precisión de ±0.11 %. Esto genera evidencia técnica irrefutable ante la Comisión Nacional de Energía Eléctrica (CNEE) sobre la mala calidad del suministro, un problema que afecta silenciosamente a miles de hogares y daña electrodomésticos sin que los usuarios comprendan la causa real.

Adicionalmente, se implementa una Calibración de Borde mediante la Ecuación de Arrhenius para compensar algorítmicamente las desviaciones térmicas dentro del propio nodo antes de transmitir el dato, asegurando lecturas confiables incluso bajo temperaturas extremas.

## *C. Resiliencia Total: Protocolo Reticulum*

Para escenarios de desastre total en los que incluso LoRaWAN pueda verse afectado, se implementa el protocolo Reticulum Network Stack (RNS) sobre los enlaces de radio LoRa [13]. Este protocolo no requiere direcciones IP tradicionales y emplea criptografía asimétrica ED25519, lo que lo hace extremadamente resiliente. Habilita aplicaciones móviles como Sideband, que brinda a las comunidades aisladas un chat offline totalmente cifrado para coordinar emergencias.

#### *D. Ecosistema en la Nube y Publicación de Datos*

Los datos históricos se almacenan en Amazon Timestream, se publican mediante tableros de Amazon Managed Grafana y se configuran reglas automatizadas con AWS SNS para disparar alertas masivas por SMS a la ciudadanía y a las instituciones en tiempo real. Esta infraestructura permite cumplir simultáneamente el objetivo de servicio público y el modelo de negocio sostenible.

### *E. Análisis de Costos y Mantenimiento*

En términos económicos, el costo verificado de una semilla de Fase I es de Q231.75 por nodo, según los precios de adquisición reales del prototipo construido, correspondientes al núcleo funcional con el subconjunto de sensores incorporado. Un nodo con el conjunto completo de sensores previsto se aproximaría a Q500, dado que los transductores de pH y de material particulado representan una fracción considerable del total. Para la Fase III (grado industrial), el costo por nodo asciende a entre Q2,500 y Q4,000, justificado por la precisión de los sensores certificados y la durabilidad del hardware.

El mantenimiento de la red se plantea en tres niveles: actualizaciones de firmware por aire (OTA) sin necesidad de acceso físico al nodo; reemplazo periódico de sensores según su vida útil (generalmente de 2 a 5 años según el fabricante); e inspección presencial anual del sistema de alimentación (panel solar y batería). El costo de mantenimiento anual estimado para la Fase III es de Q150 a Q300 por nodo.

#### V. IMPLEMENTACIÓN Y RESULTADOS EXPERIMENTALES

### *A. Prototipo Construido*

Se implementó una red piloto funcional de cuatro nodos. El diseño original contemplaba cinco, pero no fue posible conseguir una quinta placa ESP32-S3 en el mercado local: las existencias se agotaron en los proveedores consultados de la Ciudad de Guatemala dentro del plazo del proyecto. Con cuatro nodos se validaron igualmente las tres propiedades que el proyecto buscaba demostrar: enrutamiento multi-salto, almacenamiento local ante caída del enlace y comunicación de emergencia sin infraestructura comercial.

Cada nodo integra un microcontrolador ESP32-S3, un transceptor nRF24L01+PA+LNA con antena SMA externa y sensores según su rol. El firmware ejecuta FreeRTOS con tareas ancladas explícitamente a cada núcleo: el Núcleo 1 realiza la adquisición de sensores y el Núcleo 0 atiende la red mesh y el servidor web local. Las tareas se comunican mediante colas de FreeRTOS y no por variables compartidas, para evitar condiciones de carrera entre núcleos.

#### *B. Topología de Conexión e Interfaces*

La Tabla II detalla la asignación de pines y las interfaces de comunicación empleadas en cada nodo.

| Función | Interfaz | GPIO | Observación |
|---|---|---|---|
| nRF24L01+ SCK | SPI | 12 | Bus FSPI remapeado |
| nRF24L01+ MISO | SPI | 13 | — |
| nRF24L01+ MOSI | SPI | 11 | — |
| nRF24L01+ CSN | SPI | 17 | — |
| nRF24L01+ CE | Digital | 18 | — |
| AHT20 / BMP280 | I2C | 15 / 16 | Direcciones 0x38 y 0x76 |
| MPU-6050 | I2C | 15 / 16 | Dirección 0x68, mismo bus |
| Sensor de partículas | UART2 | 21 | RX, nivel lógico 3.3 V |
| ZMPT101B (Vrms) | ADC1 | 1 | Divisor 10 k / 15 k |
| ACS712 (Irms) | ADC1 | 2 | Divisor 10 k / 15 k |
| ML8511 (UV) | ADC1 | 3 | — |
| PH4502C (pH) | ADC1 | 4 | Divisor 10 k / 15 k |
| Divisor de batería | ADC1 | 5 | 10 k / 15 k |
| MQ-135 (gases) | ADC1 | 6 | Divisor 10 k / 15 k |

*Tabla II. Asignación de pines e interfaces del nodo.*

Una restricción del silicio condiciona todo el mapa de pines: el convertidor ADC2 del ESP32-S3 queda inutilizable mientras el subsistema Wi-Fi está activo, por lo que todas las señales analógicas se asignaron exclusivamente al ADC1.

El transceptor nRF24L01+PA+LNA presenta picos de corriente superiores a 100 mA durante la transmisión. Sin un desacoplo adecuado, esos picos provocan caídas de tensión que reinician el transceptor y lo devuelven a sus valores de fábrica, dejándolo en un canal distinto al del resto de la red. Se resolvió mediante un capacitor electrolítico de 100 µF soldado directamente entre VCC y GND del módulo, complementado con un regulador dedicado.

#### *C. Acondicionamiento de Señal para el Monitoreo Eléctrico*

El monitoreo de la red eléctrica se implementa con dos transductores de bajo costo. El voltaje se mide con un ZMPT101B, transformador de precisión con aislamiento galvánico que entrega una señal centrada en VCC/2. La corriente se mide con un ACS712 de efecto Hall.

Ambos operan a 5 V, mientras que el ADC del ESP32- S3 admite un máximo de 3.3 V. Por ello, cada salida atraviesa un divisor resistivo de 10 kΩ Ω / 15 kΩ seguido de un capacitor de 100 nF que filtra el ruido de conmutación. Los valores eficaces se calculan por software: se toman 1200 muestras a 6 kHz, equivalentes a doce ciclos de la red de 60 Hz, se determina la componente continua introducida por la red de polarización y se obtiene el valor eficaz de las desviaciones respecto de esa media:

$$Vrms = \sqrt{((1/N) \cdot \Sigma (x[i] - \bar{x})^2)}$$

Se emplea la media del propio bloque de muestras en lugar de una constante fija para que la deriva térmica del divisor no distorsione la lectura. Este muestreo bloquea el procesador durante aproximadamente medio segundo —la situación de código bloqueante descrita en la Sección II— lo que constituye la justificación empírica de la arquitectura de doble núcleo: si la adquisición y la radio compartieran núcleo, la malla quedaría desatendida en cada ciclo de medición.

#### *D. Caracterización del Enlace*

El nRF24L01+ no proporciona una medida de RSSI: únicamente dispone de un detector de potencia recibida de un solo bit. Por ello, la calidad del enlace se caracteriza mediante el Packet Delivery Ratio (PDR), definido como la razón entre transmisiones confirmadas e intentadas, métrica estándar en la literatura de redes de sensores inalámbricos. Se evaluaron dos despliegues con topologías distintas; las distancias y elevaciones se obtuvieron mediante Google Earth.

| Enlace | Distancia | Δ elevación | Saltos | PDR |
|---|---|---|---|---|
| Gateway → N2 | 70.28 m | −0.17 m | 1 | 76.0 % |
| N2 → N1 | 123.52 m | −7.27 m | 2 | 70.0 % |
| N1 → N3 | 47.84 m | −1.12 m | 3 | 62.5 % |

*Tabla III. Campus URL, topología en cascada. Obstáculos: arbolado y vehículos. Trayecto total: 241.64 m.*

| Enlace | Distancia | Δ elevación | Saltos | PDR |
|---|---|---|---|---|
| Gateway → N3 | 26.28 m | +1.76 m | 1 | 87.5 % |
| N3 → N1 | 50.48 m | −0.96 m | 2 | 84.4 % |
| N3 → N2 | 58.50 m | −1.96 m | 2 | 89.1 % |

*Tabla IV. Zona 10 de Mixco, topología en árbol. Obstáculos: viviendas, vehículos y desniveles.*

## *E. Discusión de los Resultados*

El hallazgo principal es que, en el rango de distancias evaluado, el número de saltos incide más sobre el PDR que la distancia física. En el segundo escenario, un enlace de 58.50 m a dos saltos alcanza el 89.1 %, mientras que en el primero un enlace de 47.84 m a tres saltos desciende al 62.5 %, pese a ser un tramo más corto.

Ajustando los datos del primer escenario a un modelo multiplicativo por salto, la degradación resulta de aproximadamente 9.3 % por cada salto adicional. El PDR medio de la topología en cascada fue de 69.5 %, frente al 87.0 % de la topología en árbol. De aquí se deriva un criterio de diseño aplicable a la Fase II: conviene privilegiar topologías ramificadas sobre cadenas lineales, minimizando la profundidad del árbol aunque ello implique enlaces individuales más largos.

Un segundo resultado, obtenido durante las pruebas, es que los módulos con amplificador integrado presentan degradación por saturación del receptor a distancias muy cortas. A separaciones inferiores a dos metros con potencia máxima, la tasa de entrega cae drásticamente, mientras que los mismos módulos operan correctamente a decenas de metros. El nivel de potencia debe por tanto adaptarse a la distancia prevista.

## *F. Resiliencia y Comunicación de Emergencia*

Al desconectar el nodo maestro, las semillas continuaron adquiriendo telemetría y almacenándola en la memoria flash interna. Al restablecerse el maestro, los nodos se reasociaron automáticamente y transmitieron la información acumulada, identificada con una marca de paquete diferido. El mismo comportamiento se reprodujo al retirar el nodo intermedio que actuaba como padre de otros dos: la red reconstruyó sus rutas sin intervención.

Se implementó además un servicio de mensajería de texto sobre la misma malla, accesible desde el navegador de cualquier teléfono conectado al punto de acceso local de cualquier nodo, sin internet ni infraestructura comercial. El paquete de mensaje se dimensionó en 24 bytes: la cabecera de la capa de red ocupa 8 de los 32 bytes del frame del nRF24L01+, siendo ese el máximo transmisible sin fragmentación. Se priorizó un único frame porque, con tasas de entrega del orden del 70 %, cada fragmento adicional reduce multiplicativamente la probabilidad de entregar el mensaje completo.

#### *G. Presupuesto Energético*

Se realizó una medición indirecta del consumo alimentando un nodo desde una batería externa de capacidad conocida durante una hora de operación continua, con el punto de acceso Wi-Fi activo y la malla en funcionamiento. La descarga registrada fue del 4 % sobre una capacidad de 10 600 mAh, equivalente a 1.36 W entregados al nodo una vez descontadas las pérdidas del convertidor elevador. Este valor supera en un factor de 2.2 la estimación derivada de las hojas de datos.

| Parámetro | Valor |
|---|---|
| Potencia media medida | 1.36 W |
| Consumo diario | 32.6 Wh |
| Autonomía con batería de 4000 mAh | 10.9 h |
| Aporte del panel de 2 W (4 h de sol pico) | 8.0 Wh/día |
| Déficit diario | 24.6 Wh |
| Panel mínimo requerido | 8.2 W (10.6 W con pérdidas) |

*Tabla V. Presupuesto energético derivado de la medición de campo.*

El resultado es determinante para el diseño: la configuración evaluada no es sostenible con el panel de 2 W previsto, ni alcanza autonomía nocturna con la batería especificada. El punto de acceso Wi-Fi, mantenido permanentemente activo, resulta ser el consumidor dominante. De aquí se derivan dos correcciones para la Fase II: activar la capa Fog únicamente bajo demanda e incrementar el panel fotovoltaico a un mínimo de 10 W. Este es precisamente el tipo de restricción que solo se manifiesta al construir el prototipo.

Debe señalarse la limitación del método: el indicador de carga de la batería empleada tiene una resolución del 1 %, lo que introduce una incertidumbre cercana al ±12 % sobre el valor obtenido. Una caracterización con instrumentación dedicada queda como trabajo futuro.

#### *H. Costo del Nodo*

El costo verificado de los cuatro nodos construidos ascendió a Q927, equivalentes a Q231.75 por nodo, según precios de adquisición reales en el mercado guatemalteco durante 2026. Esta cifra corresponde al núcleo funcional del nodo con el subconjunto de sensores efectivamente incorporado, y se sitúa por debajo del rango de Q300 a Q500 estimado de forma preliminar, lo que confirma la premisa de bajo costo de la propuesta.

#### VI. ANÁLISIS DE VIABILIDAD Y ESCALABILIDAD

El proyecto es viable en tres dimensiones:

**Viabilidad técnica:** todos los componentes propuestos son comerciales, están disponibles en el mercado y cuentan con documentación abierta. La arquitectura progresiva por fases permite comenzar con una inversión mínima y escalar según los resultados.

**Viabilidad legal:** el uso de las bandas de radio propuestas está amparado por la SIT [7]. Las normas de metrología seleccionadas (COGUANOR, IEC, ISO) son reconocidas tanto a nivel local como internacional.

**Viabilidad económica:** el modelo de venta de datos ambientales hiper-locales no tiene competencia directa en Guatemala con datos de acceso público. Dado que el MARN depende actualmente de fuentes externas para sus mediciones,

existe una oportunidad real de mercado para ofrecer esta información como servicio.

En cuanto a escalabilidad, el proyecto puede evolucionar de tres maneras: como tesis de grado con el piloto en la URL; como proyecto de investigación financiado con fondos universitarios o gubernamentales; y finalmente como empresa de datos ambientales a escala nacional bajo un modelo Environmental Data as a Service (EDaaS).

# VII. CONCLUSIONES

Este artículo demuestra que es técnicamente factible construir una arquitectura IoT descentralizada que no dependa exclusivamente de la infraestructura comercial de telecomunicaciones. Al abordar el diseño a través de tres fases de escalabilidad progresiva, se estructura una solución que responde directamente a la crisis de información ambiental en Guatemala.

El prototipo con ESP32 y FreeRTOS resuelve los problemas clásicos de código bloqueante, y su validación experimental aportó resultados que no se obtienen del análisis conceptual: una degradación del PDR de aproximadamente 9.3 % por salto adicional, la superioridad de las topologías ramificadas sobre las lineales y la insuficiencia del panel fotovoltaico inicialmente dimensionado. La integración del framework ESP-Claw, prevista para la Fase II, llevará la Inteligencia Artificial al borde con configuración dinámica mediante lenguaje natural.

La transición a LoRaWAN garantiza cobertura en zonas rurales y topografías complejas dentro del marco legal vigente. Al escalar a componentes de grado industrial con calibración matemática en el propio nodo, los datos recolectados adquieren el peso legal necesario para fiscalizar problemas de calidad del agua, emisión de contaminantes y variaciones de voltaje.

El caso piloto en la URL representa un punto de entrada concreto y controlado para validar la arquitectura, capacitar estudiantes y generar los primeros conjuntos de datos comercializables. La red propuesta va más allá de la telemetría tradicional: al garantizar comunicación resiliente en emergencias mediante el Reticulum Network Stack y habilitar un modelo de negocio sostenible, el proyecto se consolida como una herramienta de empoderamiento social, devolviendo conectividad, voz y visibilidad a las comunidades marginadas de Guatemala.

# AGRADECIMIENTOS

Los autores agradecen al cuerpo docente de la Universidad Rafael Landívar por el apoyo académico y la guía brindada durante el desarrollo de esta investigación.

### REFERENCIAS

- [1] Instituto Nacional de Estadística (INE), "Encuesta Nacional de Desarrollo en Salud (ENDESA) 2025: Indicadores de calidad de agua," Guatemala, 2026. [En línea]. Disponible: https://www.ine.gob.gt/wp-content/uploads/2026/04/INFO-CALIDAD-DE-AGUA.pdf. [2] Laboratorio de Monitoreo del Aire (LMA), Facultad de Ciencias Químicas y Farmacia, Universidad de San Carlos de Guatemala, "Informe Anual del Laboratorio de Monitoreo del Aire 2018," Guatemala City, Guatemala, 2019. [En línea]. Disponible: http://aireguate.blogspot.com/. [3] A. Al-Fuqaha, M. Guizani, M. Mohammadi, M. Aledhari, and
- M. Ayyash, "Internet of Things: A Survey on Enabling Technologies, Protocols, and Applications," IEEE Communications Surveys & Tutorials, vol. 17, no. 4, pp. 2347–2376, 4th Quart. 2015, doi: 10.1109/COMST.2015.2444095. [4] Espressif Systems, "ESP32 Series Datasheet," v5.3, 2024. [En línea]. Disponible: https://www.espressif.com/sites/default/files/documentation/ esp32\_datasheet\_en.pdf. [5] Environmental Protection Agency (EPA), "Air Sensor Guidebook," Office of Research and Development, EPA 600/R-14/159, Washington D.C., EE. UU., 2014. [En línea]. Disponible: https://cfpub.epa.gov/si/si\_public\_record\_Report.cfm? Lab=NERL&dirEntryId=277996. [6] Espressif Systems, "ESP-Claw: Edge AI Agent Framework for ESP32," Technical Documentation, 2025. [En línea]. Disponible: https://github.com/espressif/esp-claw [7] Superintendencia de Telecomunicaciones (SIT), "Tabla Nacional de Atribución de Frecuencias (TNAF)," Guatemala, elaborada conforme a la Ley General de Telecomunicaciones (Decreto 94-96 del Congreso de la República). [En línea]. Disponible: https://sit.gob.gt/tabla-nacional-de-atribucionde-frecuencias.html. [Accedido: 6-sep-2026]. [8] LoRa Alliance, "LoRaWAN L2 1.0.4 Specification (TS001- 1.0.4)," oct. 2020. [En línea]. Disponible: https://loraalliance.org/wp-content/uploads/2021/11/LoRaWAN-Link-Layer-Specification-v1.0.4.pdf

[9] A. Banks y R. Gupta, "MQTT Version 3.1.1," OASIS Standard, 2014. [En línea]. Disponible: http://docs.oasisopen.org/mqtt/mqtt/v3.1.1/os/mqtt-v3.1.1-os.html [10] International Organization for Standardization (ISO), "ISO 21501-4:2018, Determination of particle size distribution — Single particle light interaction methods — Part 4: Light scattering airborne particle counter for clean spaces," Ginebra, Suiza, 2018. [En línea]. Disponible: https://www.iso.org/standard/58073.html. [11] Comisión Guatemalteca de Normas (COGUANOR), "Norma Técnica Guatemalteca NTG 29001, 1ª Revisión/Corrigendum 1: Agua para consumo humano (agua potable). Especificaciones," Ministerio de Economía, Guatemala, 2025. [En línea]. Disponible: https://www.dsnc.gob.gt. [Accedido: 6-sep-2026]. [12] International Electrotechnical Commission (IEC), "IEC 62053-22:2020, Electricity metering equipment — Particular requirements — Part 22: Static meters for AC active energy (classes 0,1S, 0,2S and 0,5S)," ed. 2.0, Ginebra, Suiza, 2020. [En línea]. Disponible: https://webstore.iec.ch/. [13] M. Qvist, "Reticulum Network Stack Manual," unsigned.io. [En línea]. Disponible: https://reticulum.network/manual/.
