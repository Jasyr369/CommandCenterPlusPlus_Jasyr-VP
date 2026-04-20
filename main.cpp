#include <iostream>
#include <string>
#include <list>
#include <map>
#include <functional>
#include <stdexcept>

// ++++++++++++++++++++++++++++++++++++++++++++++++++
// 1. CLASE DEL DOMINIO
// ++++++++++++++++++++++++++++++++++++++++++++++++++
class Entity {
private:
    std::string name;
    int health;
    float x;
    float y;

public:
    Entity(std::string n, int hp, float startX, float startY)
        : name(n), health(hp), x(startX), y(startY) {}

    // Modificadores
    void setName(const std::string& n) { name = n; }
    void addHealth(int amount) { health += amount; if(health < 0) health = 0; }
    void setPosition(float newX, float newY) { x = newX; y = newY; }

    // Consultores
    std::string getName() const { return name; }
    int getHealth() const { return health; }

    std::string getStatusString() const {
        return "[" + name + " | HP: " + std::to_string(health) +
               " | Pos: (" + std::to_string(x) + ", " + std::to_string(y) + ")]";
    }
};

// ++++++++++++++++++++++++++++++++++++++++++++++++++
// 2. TIPO DE COMANDO
// ++++++++++++++++++++++++++++++++++++++++++++++++++
using Command = std::function<void(const std::list<std::string>&)>;

// ++++++++++++++++++++++++++++++++++++++++++++++++++
// 3. MOTOR DE COMANDOS
// ++++++++++++++++++++++++++++++++++++++++++++++++++
class CommandCenter {
private:
    std::map<std::string, Command> commands;
    std::list<std::string> history;
    std::map<std::string, std::list<std::pair<std::string, std::list<std::string>>>> macros;

    // Hacemos una referencia a Entity para registrar el antes o después en el historial
    Entity& targetEntity;

public:
    CommandCenter(Entity& e) : targetEntity(e) {}

    // Registramos comando individual
    void registerCommand(const std::string& name, Command cmd) {
        commands[name] = cmd;
        std::cout << "-> Comando registrado: " << name << "\n";
    }

    // Ejecutamos comando individual
    void execute(const std::string& name, const std::list<std::string>& args) {
        std::map<std::string, Command>::iterator it = commands.find(name);

        if (it != commands.end()) {
            std::string stateBefore = targetEntity.getStatusString();
            try {
                it->second(args); // Esto ejecuta el callable
                std::string stateAfter = targetEntity.getStatusString();
                history.push_back("CMD: " + name + " | Antes: " + stateBefore + " | Despues: " + stateAfter);
            } catch (const std::exception& e) {
                std::cout << "[ERROR] Falla en comando '" << name << "': " << e.what() << "\n";
            }
        } else {
            std::cout << "[ERROR] Comando no encontrado: " << name << "\n";
        }
    }

    // Eliminamos comando dinámicamente
    void removeCommand(const std::string& name) {
        std::map<std::string, Command>::iterator it = commands.find(name);
        if (it != commands.end()) {
            commands.erase(it);
            std::cout << "-> Comando eliminado: " << name << "\n";
        } else {
            std::cout << "[ERROR] No se pudo eliminar. Comando no existe: " << name << "\n";
        }
    }

    // Registramos Macro
    void registerMacro(const std::string& name, const std::list<std::pair<std::string, std::list<std::string>>>& steps) {
        macros[name] = steps;
        std::cout << "-> Macro registrada: " << name << "\n";
    }

    // Ejecutamos Macro
    void executeMacro(const std::string& name) {
        std::map<std::string, std::list<std::pair<std::string, std::list<std::string>>>>::iterator macroIt = macros.find(name);

        if (macroIt != macros.end()) {
            std::cout << "\n++++ Ejecutando Macro: " << name << " ++++\n";
            std::list<std::pair<std::string, std::list<std::string>>>::iterator stepIt;

            for (stepIt = macroIt->second.begin(); stepIt != macroIt->second.end(); ++stepIt) {
                execute(stepIt->first, stepIt->second);
            }
            std::cout << "++++ Fin de Macro ++++\n\n";
        } else {
            std::cout << "[ERROR] Macro no encontrada: " << name << "\n";
        }
    }

    // Imprimimos historial
    void printHistory() {
        std::cout << "\n--- HISTORIAL DE EJECUCION ---\n";
        std::list<std::string>::iterator it;
        for (it = history.begin(); it != history.end(); ++it) {
            std::cout << *it << "\n";
        }
        std::cout << "------------------------------\n";
    }
};

// ++++++++++++++++++++++++++++++++++++++++++++++++++
// 4. IMPLEMENTACIONES DE COMANDOS
// ++++++++++++++++++++++++++++++++++++++++++++++++++

// Variante A: Función Libre
void renameFunction(Entity& entity, const std::list<std::string>& args) {
    if (args.empty()) throw std::invalid_argument("Faltan argumentos. Uso: rename <nuevo_nombre>");
    entity.setName(args.front());
}

// Variante C: Functor (Mantiene estado propio)
class TeleportFunctor {
private:
    Entity& entity;
    int usageCount; // Estado interno del functor
public:
    TeleportFunctor(Entity& e) : entity(e), usageCount(0) {}

    void operator()(const std::list<std::string>& args) {
        if (args.size() < 2) throw std::invalid_argument("Faltan argumentos. Uso: teleport <x> <y>");

        std::list<std::string>::const_iterator it = args.begin();
        float x = std::stof(*it);
        ++it;
        float y = std::stof(*it);

        entity.setPosition(x, y);
        usageCount++;
        std::cout << "(Teleport usado " << usageCount << " veces)\n";
    }
};

// ++++++++++++++++++++++++++++++++++++++++++++++++++
// 5. DEMOSTRACIÓN (main)
// ++++++++++++++++++++++++++++++++++++++++++++++++++
int main() {
    // Creación de entidad
    Entity player("Heroe", 100, 0.0f, 0.0f);
    CommandCenter center(player);

    std::cout << "++++ CONFIGURACION DE COMANDOS ++++\n";

    // 1. Registramos la Función Libre usando std::bind para adaptar la firma
    using namespace std::placeholders;
    center.registerCommand("rename", std::bind(renameFunction, std::ref(player), _1));

    // 2. Registramos la Expresión Lambda
    center.registerCommand("heal", [&player](const std::list<std::string>& args) {
        if (args.empty()) throw std::invalid_argument("Faltan argumentos. Uso: heal <cantidad>");
        int amount = std::stoi(args.front());
        player.addHealth(amount);
    });

    center.registerCommand("damage", [&player](const std::list<std::string>& args) {
        if (args.empty()) throw std::invalid_argument("Faltan argumentos. Uso: damage <cantidad>");
        int amount = std::stoi(args.front());
        player.addHealth(-amount);
    });

    center.registerCommand("status", [&player](const std::list<std::string>& args) {
        // Comando sin argumentos que solo lee el estado
        std::cout << "Estado actual: " << player.getStatusString() << "\n";
    });

    // 3. Registramos Functor
    TeleportFunctor tp(player);
    center.registerCommand("teleport", tp);

    // Registramos Macros (Al menos 3 requeridas)
    center.registerMacro("combo_curacion", {
        {"teleport", {"10.5", "20.0"}},
        {"heal", {"50"}},
        {"status", {}}
    });

    center.registerMacro("combo_ataque", {
        {"damage", {"30"}},
        {"rename", {"Heroe_Herido"}},
        {"status", {}}
    });

    center.registerMacro("reset_seguro", {
        {"teleport", {"0.0", "0.0"}},
        {"heal", {"100"}},
        {"rename", {"Heroe_Restaurado"}}
    });

    std::cout << "\n++++ EJECUCION DE COMANDOS (Validos) ++++\n";
    center.execute("rename", {"Caballero"});
    center.execute("damage", {"40"});
    center.execute("teleport", {"100.5", "50.2"});
    center.execute("status", {});

    std::cout << "\n++++ EJECUCION DE COMANDOS (Invalidos / Errores controlados) ++++\n";
    center.execute("heal", {});         // Faltan argumentos
    center.execute("teleport", {"A", "B"}); // Argumentos no numéricos
    center.execute("volar", {});        // Comando no existe

    std::cout << "\n++++ EJECUCION DE MACROS ++++\n";
    center.executeMacro("combo_curacion");
    center.executeMacro("combo_ataque");
    center.executeMacro("reset_seguro");

    std::cout << "\n++++ ELIMINACION DINAMICA ++++\n";
    center.removeCommand("rename");
    center.execute("rename", {"Intento_Fallido"}); // Ya no existe

    // Visualizar Historial Final
    center.printHistory();

    return 0;
}