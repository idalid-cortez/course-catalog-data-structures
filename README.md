# course-catalog-data-structures
Diseño y análisis de estructuras de datos (vector, tabla hash y BST) para el sistema de asesoría de cursos ABCU, con validación de prerrequisitos, ordenamiento alfanumérico y selección fundamentada en tabla hash.

Reflexión sobre el diseño de software y las estructuras de datos
1. ¿Cuál fue el problema que estaba resolviendo en los proyectos de este curso?

El problema central de este curso fue diseñar un sistema de asesoría académica capaz de cargar cursos desde un archivo, validar sus prerrequisitos, listar los cursos de Ciencias de la Computación en orden alfanumérico y consultar la información de un curso específico sin sacrificar claridad ni rendimiento.

Más allá de conseguir que el programa funcionara, el objetivo real fue comparar distintas implementaciones de una misma lógica utilizando diversas estructuras de datos, para comprender qué aporta y qué costo representa cada una dentro del ecosistema completo del sistema. Esto implica considerar desde los patrones de uso promedio hasta las prioridades de funcionamiento, como el tiempo de ejecución y el consumo de memoria.

En mi diseño, esa comparación se materializó mediante el contraste entre un vector con memoria contigua, una tabla hash con encadenamiento y un árbol binario de búsqueda (BST). Un vector es sencillo de recorrer y ordenar mediante std::sort, aunque redimensionarlo o realizar búsquedas sin mantenerlo ordenado puede resultar costoso. Un BST facilita los recorridos ordenados, aunque depende de su balanceo para evitar que su rendimiento se degrade hasta 𝑂(𝑛). Por su parte, una tabla hash con cubetas encadenadas requiere un poco más de memoria para gestionar sus elementos y controlar el factor de carga, pero compensa este costo con búsquedas de complejidad promedio 𝑂(1) para el volumen acotado del catálogo.

2. ¿Cómo abordé el problema?

Para abordar el problema, partí de la premisa de que comprender las estructuras de datos es indispensable para tomar decisiones de arquitectura justificadas y no arbitrarias. Realicé un análisis puntual de las ventajas y limitaciones de cada estructura en el contexto del Proyecto 1, contrastando listas enlazadas y encadenamiento, vectores y árboles binarios de búsqueda (BST).

Posteriormente, evalué cómo se ajustaba cada alternativa a las necesidades particulares del sistema, considerando las operaciones de lectura, validación de prerrequisitos y consulta de información. Esto permitió comprender que la elección de una estructura de datos debe responder a las características del problema y no simplemente a las preferencias de implementación. Después de identificar eso, debí decidir cuál era la prioridad de mi programa. En mi caso, decidí darle prioridad a la eficiencia en tiempo sobre la de espacio, lo que me inclinó por elegir una tabla hash.

3. ¿Cómo superé los obstáculos que encontré durante las actividades o el proyecto?

Para superar los obstáculos, trabajé de manera incremental, resolviendo primero la validación en dos pasadas, después la implementación de la estructura de datos y, finalmente, el menú de interacción y las funcionalidades de ordenamiento.

También consulté mis apuntes con regularidad para internalizar los conceptos que iba leyendo antes de trasladarlos al pseudocódigo o a la implementación. Esta metodología me permitió abordar los problemas de manera más organizada, evitando acumular dificultades y facilitando la comprensión de cada componente antes de integrarlo al sistema completo.

4. ¿De qué manera mi trabajo en este proyecto ha ampliado mi enfoque en el diseño de software y el desarrollo de programas?

Este proyecto me llevó a diseñar considerando los trade-offs de cada decisión técnica, en lugar de buscar una única solución universal. Aprendí a separar la validación de datos, la representación interna de la estructura y la presentación y ordenamiento de la información, de manera que la elección de cada componente responda a las prioridades particulares del sistema.

Ahora comprendo con mayor claridad que un diseño de software eficiente requiere evaluar qué operaciones son prioritarias y qué recursos pueden comprometerse para optimizarlas. Por ejemplo, un sistema que prioriza consultas rápidas puede beneficiarse de una tabla hash, mientras que uno que requiere recorridos ordenados puede encontrar mayores ventajas en un árbol de búsqueda.

5. ¿Cómo ha evolucionado mi trabajo en este proyecto en la forma de escribir programas que sean de fácil mantenimiento, legibles y adaptables?

Mi enfoque ha evolucionado hacia una mayor modularidad. He aprendido a encapsular reglas y operaciones en funciones auxiliares, utilizar enumeraciones (enum) para representar estados o menús, validar las entradas del usuario y detectar errores de formato antes de realizar operaciones sobre los datos.

Asimismo, he comprendido la importancia de aprovechar las herramientas que ofrecen las bibliotecas estándar, como std::sort, en lugar de reimplementar algoritmos que pueden resultar más propensos a errores. Hacer uso de librerías optimizadas es ideal para impulsarnos del trabajo de otros programadores y crear sistemas más complejos y funcionales sin tener que iniciar desde cero cada aspecto de la implementación.

En conjunto, estas prácticas me han permitido desarrollar una mayor conciencia sobre la importancia de escribir código que no solamente cumpla con los requisitos inmediatos, sino que también sea comprensible, mantenible y adaptable ante futuras modificaciones. Considero que este criterio representa uno de los aprendizajes más importantes del curso y una herramienta que podré trasladar a proyectos de mayor complejidad y en un entorno profesional.
