#include <algorithm>
#include <cctype>
#include <climits>
#include <fstream>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <vector>

using namespace std;

// Enumeración de opciones del menú principal (limpieza y legibilidad)
enum MenuOption {
    LOAD_DATA = 1, //Cargar datos
    PRINT_ALL_COURSES = 2, //Imprimir cursos
    PRINT_COURSE_INFO = 3, //Imprimir información de curso
    EXIT_PROGRAM = 9 //Salir
};

// Estructura que representa un curso académico y sus prerrequisitos
struct Course {
    string courseNumber; //ID
    string courseTitle; //Título
    vector<string> prerequisites; //Vector de pre-requisitos del curso
};

// Nodo de cubeta en la tabla hash (encadenamiento separado sobre vector de nodos base)
struct HashNode {
    Course course; //Curso
    unsigned int key; //Llave 
    HashNode* next; //Puntero al siguiente nodo

    HashNode() : course(), key(UINT_MAX), next(nullptr) {}// Constructor por defecto: curso vacío,
                                                          // clave (cubeta marcada como no utilizada) y sin siguiente nodo (nullptr)

    // Constructor parametrizado para inicializar un curso y su clave con encadenamiento nulo
    HashNode(const Course& newCourse, unsigned int newKey)
        : course(newCourse), key(newKey), next(nullptr) {} // Sin siguiente nodo por defecto
};

// Tabla Hash con encadenamiento para almacenar y consultar cursos en O(1) promedio
class CourseHashTable {
private:
    static const unsigned int DEFAULT_TABLE_SIZE = 53; //Para un load factor de 0.1509 sabiendo que tenemos 8 cursos, con espacio para agregar más
    vector<HashNode> nodes;
    unsigned int tableSize;

/*************************************
* Función para limpiar los espacios 
 *************************************/

    // Elimina espacios en blanco al inicio y al final de una cadena
    static string trim(const string& str) { //Recibe la cadena por referencia para evitar copiarla
        size_t start = 0; // Índice del primer carácter no vacío desde la izquierda
        while (start < str.size() && isspace(static_cast<unsigned char>(str[start]))) { //Mientras el índice esté dentro del rango del string y SÍ sea un espacio en blanco
            ++start; //Avanza al siguiente carácter mientras siga encontrando espacios al inicio
        }

        size_t end = str.size(); // Comienza al final del string para recortar espacios de cierre
        while (end > start && isspace(static_cast<unsigned char>(str[end - 1]))) { // Retrocede mientras no cruce 'start' y el último carácter sea espacio
            --end;
        }

        return str.substr(start, end - start); // Devuelve solo el texto limpio entre 'start' y 'end'
    }

    // Convierte una cadena a mayúsculas para normalizar códigos de curso
    static string toUpper(const string& str) {
        string result = str; // Crea una copia local para no modificar el string original
        for (char& ch : result) { //Itera sobre cada caracter del string por referencia
            ch = static_cast<char>(toupper(static_cast<unsigned char>(ch)));
        }
        return result; //Devuelve la cadena ya en mayúscula
    }

    // Divide una línea CSV por coma limpiando espacios en cada campo
    static vector<string> splitCsvLine(const string& line) {
        vector<string> tokens; // Almacena cada campo separado de la línea
        stringstream ss(line); // Convierte la línea en un flujo de texto para leerla por partes
        string token; // Guarda temporalmente cada campo extraído antes de la siguiente coma

        while (getline(ss, token, ',')) { // Lee hasta encontrar una ',' o llegar al final de la línea
            tokens.push_back(trim(token)); // Limpia espacios sobrantes del campo y lo agrega al vector (llamada a función trim)
        }

        return tokens; // Devuelve todos los campos ya separados y recortados
    }

    // Verifica si un código ya se encuentra en la lista de IDs válidos
    static bool isValidCourseId(const vector<string>& validIds, const string& candidate) {
    string normalized = toUpper(trim(candidate)); // Limpia espacios y pasa a mayúsculas el código candidato
    for (const string& id : validIds) { // Recorre cada ID de curso registrado como válido
        if (toUpper(id) == normalized) { // Compara en mayúsculas para evitar fallos por diferencia de caja
            return true; // Coincidencia encontrada: el código es válido
        }
    }
    return false; // No se encontró el código en la lista de IDs válidos
}

    // Comparador auxiliar para ordenar cursos alfabéticamente de menor a mayor por courseNumber
    static bool compareCoursesAlphanumeric(const Course& courseA, const Course& courseB) {
        // Retorna true si courseA va antes que courseB en orden lexicográfico
        return courseA.courseNumber < courseB.courseNumber;
    }

    // Libera todos los nodos dinámicos encadenados tras cada nodo base
    void clearLinkedChains() {
    for (unsigned int i = 0; i < nodes.size(); ++i) { // Recorre cada cubeta del vector de nodos base
        HashNode* current = nodes[i].next; // Apunta al primer nodo encadenado tras la cubeta i (si existe)
        while (current != nullptr) { // Avanza mientras haya nodos dinámicos en la cadena
            HashNode* temp = current; // Guarda el nodo actual para no perder la referencia al liberarlo
            current = current->next; // Mueve el puntero al siguiente nodo antes de borrar el actual
            delete temp; // Libera la memoria dinámica del nodo encadenado
        }
        nodes[i].course = Course(); // Reinicia el curso del nodo base a un estado vacío
        nodes[i].key = UINT_MAX; // Marca la cubeta como vacía/disponible
        nodes[i].next = nullptr; // Deja el enlace siguiente de la cubeta en nulo
    }
}

public:
    // Constructor: inicializa el tamaño de la tabla y reserva las cubetas base
    explicit CourseHashTable(unsigned int size = DEFAULT_TABLE_SIZE) // 'explicit' evita conversiones implícitas no deseadas desde un entero
        : tableSize(size > 0 ? size : DEFAULT_TABLE_SIZE) { // Usa 'size' si es positivo; de lo contrario, recurre al tamaño por defecto
        nodes.resize(tableSize); // Crea 'tableSize' cubetas vacías en el vector de nodos base
    }

    // Destructor: libera todos los nodos dinámicos encadenados al destruir la tabla
    ~CourseHashTable() {
        clearLinkedChains(); // Evita fugas de memoria borrando las cadenas en cada cubeta
    }

    // Calcula el índice de cubeta a partir del código del curso
    unsigned int hash(const string& courseNumber) const { // 'const' al final indica que este método no modifica el estado de la tabla para evitar modificaciones accidentales
    unsigned long hashValue = 0; // Acumulador numérico para construir el valor hash del texto
    for (unsigned char ch : toUpper(trim(courseNumber))) { // Normaliza el código y recorre cada carácter como unsigned char
        // Multiplica por 31 (base prima común en hashing de cadenas) y suma el código del carácter para que el orden influya
        hashValue = (hashValue * 31UL) + static_cast<unsigned long>(ch);
    }
    // Aplica módulo con tableSize para ajustar el resultado al rango válido [0, tableSize - 1]
    return static_cast<unsigned int>(hashValue % tableSize);
}

    // Inserta un curso en la tabla hash; si la cubeta está ocupada, encadena al final
    void insert(const Course& newCourse) {
    unsigned int bucketIndex = hash(newCourse.courseNumber); // Calcula el índice de cubeta correspondiente al código del curso
    HashNode* baseNode = &(nodes.at(bucketIndex)); // Obtiene un puntero al nodo base de esa cubeta (con verificación de rango)

    if (baseNode->key == UINT_MAX) { // Si la cubeta está vacía, almacena el curso directamente en el nodo base
        baseNode->course = newCourse;
        baseNode->key = bucketIndex;
        baseNode->next = nullptr;
        return;
    }

    if (baseNode->course.courseNumber == newCourse.courseNumber) { // Si el curso ya existe en el nodo base, actualiza sus datos
        baseNode->course = newCourse;
        return;
    }

    HashNode* current = baseNode; // Comienza a recorrer la cadena desde el nodo base
    while (current->next != nullptr) { // Avanza hasta el último nodo encadenado de la cubeta
        if (current->next->course.courseNumber == newCourse.courseNumber) { // Si el curso ya está en la cadena, lo actualiza
            current->next->course = newCourse;
            return;
        }
        current = current->next;
    }

    current->next = new HashNode(newCourse, bucketIndex); // Crea y enlaza un nuevo nodo al final de la cadena por colisión
}

    // Busca y retorna un puntero al curso solicitado (nullptr si no existe)
    const Course* search(const string& courseNumber) const {
    string target = toUpper(trim(courseNumber)); // Limpia espacios y convierte el código buscado a mayúsculas
    unsigned int bucketIndex = hash(target); // Obtiene el índice de cubeta donde debería encontrarse el curso
    const HashNode* baseNode = &(nodes.at(bucketIndex)); // Apunta al nodo base de la cubeta calculada

    if (baseNode->key == UINT_MAX) { // Si la cubeta está vacía, el curso no existe en la tabla
        return nullptr;
    }

    if (baseNode->course.courseNumber == target) { // Si coincide en el nodo base, devuelve la dirección de su curso
        return &(baseNode->course);
    }

        const HashNode* current = baseNode->next; // Pasa al primer nodo encadenado (si hubo colisiones en esta cubeta)
        while (current != nullptr) { // Recorre la lista enlazada mientras haya nodos por revisar
        if (current->course.courseNumber == target) { // Si encuentra el curso buscado, retorna su dirección
            return &(current->course);
        }
        current = current->next; // Avanza al siguiente nodo en la cadena
    }

            return nullptr; // No se encontró el curso ni en el nodo base ni en su cadena
    }

    // Carga y valida el archivo CSV en dos pasadas y puebla la tabla hash
    bool loadFromFile(const string& filePath) {
    ifstream inputFile(filePath); // Abre el archivo de entrada en modo lectura
    if (!inputFile.is_open()) { // Verifica si el archivo pudo abrirse correctamente
        cout << "Error: No se pudo abrir el archivo '" << filePath << "'." << endl;
        return false; // Indica fallo para no marcar los datos como cargados
    }

    vector<string> validCourseIds; // Almacena los códigos de curso válidos encontrados en la primera pasada
    string line; // Guarda cada línea leída del archivo

    // Fase 1: Validar formato mínimo y registrar códigos de cursos existentes
    while (getline(inputFile, line)) { // Lee línea por línea hasta alcanzar el final del archivo
        string cleanedLine = trim(line); // Elimina espacios en blanco al inicio y al final de la línea
        if (cleanedLine.empty()) { // Ignora líneas en blanco para no reportar falsos errores
            continue;
        }

        vector<string> tokens = splitCsvLine(cleanedLine); // Separa la línea en campos por coma
        if (tokens.size() < 2 || tokens[0].empty() || tokens[1].empty()) { // Exige al menos número y título de curso
            cout << "Error de formato: Linea incompleta o invalida -> " << cleanedLine << endl;
            continue;
        }

        string courseId = toUpper(tokens[0]); // Normaliza el código del curso a mayúsculas
        if (!isValidCourseId(validCourseIds, courseId)) { // Evita duplicar el mismo ID en la lista de válidos
            validCourseIds.push_back(courseId); // Registra el código de curso como existente en el catálogo
        }
    }

    // Reiniciar el flujo para la segunda pasada
    inputFile.clear(); // Limpia banderas de estado como EOF (fin de archivo) en el flujo
    inputFile.seekg(0, ios::beg); // Regresa el puntero de lectura al inicio del archivo

    clearLinkedChains(); // Limpia cualquier dato previo antes de cargar el nuevo archivo

    // Fase 2: Validar prerrequisitos, crear objetos Course e insertar en la tabla hash
    while (getline(inputFile, line)) { // Vuelve a leer el archivo desde el principio
        string cleanedLine = trim(line); // Limpia espacios externos de la línea
        if (cleanedLine.empty()) { // Omite líneas vacías
            continue;
        }

        vector<string> tokens = splitCsvLine(cleanedLine); // Divide la línea en número, título y posibles prerrequisitos
        if (tokens.size() < 2 || tokens[0].empty() || tokens[1].empty()) { // Omite líneas inválidas ya reportadas en Fase 1
            continue;
        }

        Course course; // Construye el objeto Course con los datos de esta fila
        course.courseNumber = toUpper(tokens[0]); // Guarda el número de curso normalizado en mayúsculas
        course.courseTitle = tokens[1]; // Guarda el título del curso

        for (size_t i = 2; i < tokens.size(); ++i) { // Recorre las columnas restantes a partir del índice 2 (prerrequisitos)
            if (tokens[i].empty()) { // Ignora campos vacíos (por ejemplo, comas sobrantes al final)
                continue;
            }

            string prereqCode = toUpper(tokens[i]); // Normaliza el código del prerrequisito
            if (isValidCourseId(validCourseIds, prereqCode)) { // Verifica que el prerrequisito exista como curso válido
                course.prerequisites.push_back(prereqCode); // Agrega el prerrequisito a la lista del curso
            } else {
                cout << "Error: El prerrequisito '" << prereqCode
                     << "' del curso '" << course.courseNumber
                     << "' no existe en el archivo." << endl; // Informa que el prerrequisito no está registrado
            }
        }

        insert(course); // Inserta el curso ya validado en la tabla hash
    }

    inputFile.close(); // Cierra el archivo para liberar el recurso del sistema
    cout << "Datos cargados correctamente en la tabla hash ("
         << validCourseIds.size() << " cursos registrados)." << endl;
    return true; // Confirma que la carga finalizó correctamente
}

// Recolecta todos los cursos de la tabla, los ordena alfanuméricamente y los imprime
void printAllCoursesSorted() const {
    vector<Course> sortedCourses; // Vector temporal para reunir todos los cursos de las cubetas

    for (unsigned int i = 0; i < nodes.size(); ++i) { // Recorre cada cubeta de la tabla hash
        if (nodes[i].key != UINT_MAX) { // Verifica si el nodo base de la cubeta está ocupado
            sortedCourses.push_back(nodes[i].course); // Agrega el curso almacenado en el nodo base

            const HashNode* current = nodes[i].next; // Apunta al primer nodo encadenado (si hay colisiones)
            while (current != nullptr) { // Recorre toda la cadena de colisiones de esta cubeta
                sortedCourses.push_back(current->course); // Agrega cada curso encadenado al vector
                current = current->next; // Avanza al siguiente nodo de la lista enlazada
            }
        }
    }

    if (sortedCourses.empty()) { // Comprueba si la tabla no tiene ningún curso cargado
        cout << "No hay cursos disponibles para mostrar." << endl;
        return;
    }

    sort(sortedCourses.begin(), sortedCourses.end(), compareCoursesAlphanumeric); // Ordena de menor a mayor por courseNumber

    cout << "\nLista de cursos (orden alfanumerico):" << endl;
    for (const Course& course : sortedCourses) { // Imprime cada curso ya ordenado alfanuméricamente
        cout << course.courseNumber << ", " << course.courseTitle << endl;
    }
}

// Imprime el título de un curso y el número y título de sus prerrequisitos
void printCourseInformation(const string& courseNumber) const {
    string normalizedQuery = toUpper(trim(courseNumber)); // Limpia espacios y normaliza la consulta a mayúsculas
    const Course* found = search(normalizedQuery); // Busca el curso directamente en la tabla hash

    if (found == nullptr) { // Maneja el caso en que el código ingresado no exista en la tabla
        cout << "El curso buscado no fue encontrado en el sistema (" << normalizedQuery << ")." << endl;
        return;
    }

    cout << found->courseNumber << ", " << found->courseTitle << endl; // Muestra código y título del curso

    if (found->prerequisites.empty()) { // Si el vector de prerrequisitos está vacío, indica que no tiene
        cout << "Prerrequisitos: Ninguno" << endl;
        return;
    }

    cout << "Prerrequisitos:" << endl;
    for (const string& prereqCode : found->prerequisites) { // Recorre cada código de prerrequisito del curso
        const Course* prereqCourse = search(prereqCode); // Busca el prerrequisito en la tabla para obtener su título
        if (prereqCourse != nullptr) { // Si se encuentra el curso prerrequisito, imprime su código y título
            cout << "  - " << prereqCourse->courseNumber << ": " << prereqCourse->courseTitle << endl;
        } else { // Respaldo en caso de que solo se tenga el código
            cout << "  - " << prereqCode << endl;
        }
    }
}
}; 

// Muestra el menú de asesoría ABCU
void displayMenu() {
    cout << "\n=== MENU DE ASESORIA ABCU ===" << endl;
    cout << "1. Cargar datos del archivo" << endl;
    cout << "2. Imprimir lista ordenada de cursos (CS)" << endl;
    cout << "3. Imprimir titulo y prerrequisitos de un curso" << endl;
    cout << "9. Salir" << endl;
    cout << "Seleccione una opcion: "; 
}

int main() { //Control de flujo
    CourseHashTable courseTable; // Instancia la tabla hash que contendrá los cursos
    bool dataLoaded = false; // Controla si ya se cargó un archivo antes de consultar o imprimir
    int rawInput = 0; // Almacena el número leído desde la entrada estándar
    bool keepRunning = true; // Controla la permanencia dentro del ciclo del menú

    do { // Ejecuta el menú al menos una vez y repite hasta que el usuario elija salir
        displayMenu(); // Muestra las opciones disponibles en pantalla

        if (!(cin >> rawInput)) { // Detecta si el usuario escribió algo que no es un entero válido
            cout << "Entrada invalida. Por favor ingrese un numero." << endl;
            cin.clear(); // Restablece el estado de error de cin
            cin.ignore(numeric_limits<streamsize>::max(), '\n'); // Descarta el resto de la línea inválida del búfer
            continue; // Vuelve a mostrar el menú
        }

        cin.ignore(numeric_limits<streamsize>::max(), '\n'); // Limpia el '\n' pendiente antes de usar getline

        MenuOption selectedOption = static_cast<MenuOption>(rawInput); // Convierte el entero leído a la enumeración del menú

        switch (selectedOption) { // Evalúa la opción elegida por el usuario
            case LOAD_DATA: { // Opción 1: cargar archivo de cursos
                cout << "Ingrese el nombre o ruta del archivo de datos (ABCU_Cursos_ES.csv): "; //UX poco intuitivo, pero siguiendo rúbrica de entrega
                string fileName;
                getline(cin, fileName); // Lee el nombre o ruta completo (permitiendo espacios)

                if (fileName.empty()) { // Valida que no se haya dejado vacío
                    cout << "Error: Debe ingresar un nombre de archivo valido." << endl;
                    break;
                }

                if (courseTable.loadFromFile(fileName)) { // Carga y valida el archivo en la tabla hash
                    dataLoaded = true; // Marca que ya existen datos cargados para las opciones 2 y 3
                }
                break;
            }
            case PRINT_ALL_COURSES: { // Opción 2: imprimir todos los cursos ordenados alfanuméricamente
                if (!dataLoaded) { // Impide imprimir si aún no se cargan los datos
                    cout << "Primero debe cargar los datos (Opcion 1)." << endl;
                    break;
                }
                courseTable.printAllCoursesSorted(); // Ordena e imprime la lista completa de cursos
                break;
            }
            case PRINT_COURSE_INFO: { // Opción 3: buscar e imprimir un curso y sus prerrequisitos
                if (!dataLoaded) { // Impide consultar si aún no se cargan los datos
                    cout << "Primero debe cargar los datos (Opcion 1)." << endl;
                    break;
                }
                cout << "Ingrese el numero de curso (ej. CSCI300): ";
                string courseCode;
                getline(cin, courseCode); // Lee el código del curso solicitado

                if (courseCode.empty()) { // Valida que el código no esté en blanco
                    cout << "Error: El numero de curso no puede estar vacio." << endl;
                    break;
                }

                cout << endl;
                courseTable.printCourseInformation(courseCode); // Muestra título y prerrequisitos del curso
                break;
            }
            case EXIT_PROGRAM: { // Opción 9: finalizar la ejecución del programa
                keepRunning = false; // Termina el ciclo do-while
                cout << "Saliendo del programa..." << endl;
                break;
            }
            default: { // Cualquier otro número distinto de 1, 2, 3 o 9
                cout << "Opcion no valida. Intente de nuevo." << endl;
                break;
            }
        }
    } while (keepRunning); // Continúa mientras keepRunning sea verdadero

    return 0; // Finaliza el programa indicando ejecución exitosa (el destructor limpia la memoria)
}