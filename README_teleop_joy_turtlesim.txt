===============================================================================
  PILOTER TURTLESIM AVEC UNE MANETTE - ROS 2 (C++)
  Paquet : my_teleop_joy_node      Workspace : ~/robmob_ws
===============================================================================

BUT DU PROJET
-------------
Lancer 3 noeuds ROS 2 qui communiquent entre eux :

   [manette] --> joy_linux_node --(/joy)--> controleur --(/turtle1/cmd_vel)--> turtlesim

 - joy_linux_node : lit la manette et publie son etat sur /joy
                    (type sensor_msgs/msg/Joy)
 - controleur     : NOTRE noeud. Il ecoute /joy et calcule une vitesse.
                    Il publie cette vitesse sur /turtle1/cmd_vel
                    (type geometry_msgs/msg/Twist)
 - turtlesim      : le simulateur. La tortue avance selon cmd_vel
                    (linear.x = avance, angular.z = rotation)


===============================================================================
ETAPE 0 - ENTRER DANS LE CONTENEUR DOCKER
===============================================================================

0.1  Probleme rencontre :
       "permission denied while trying to connect to the docker API
        at unix:///var/run/docker.sock"
     Cause : l'utilisateur n'est pas dans le groupe "docker".

0.2  Solution (une seule fois, sur la machine hote) :
       sudo usermod -aG docker $USER
       newgrp docker            (valable pour ce terminal uniquement)
     -> Pour que ce soit permanent : fermer la session et se reconnecter.

     Verifier :
       groups                   (doit contenir "docker")
       docker ps -a             (doit afficher un tableau, pas une erreur)

0.3  Demarrer le conteneur s'il est arrete (colonne STATUS = Exited) :
       docker start <NOM_DU_CONTENEUR>

0.4  Entrer dans le conteneur :
       cd ~/Projet_turtle/turtlebot4_env_docker/bash_scripts
       ./join_docker.bash
     ou a la main :
       docker exec -it <NOM_DU_CONTENEUR> bash

     Le prompt affiche alors "(turtlebot4) max@MBoPC".
     Pour savoir si on est dans le conteneur :
       ls /.dockerenv && echo "dans le conteneur" || echo "sur l'hote"

     Remarque : "colcon build" n'utilise pas Docker. C'est pour ca qu'il
     marchait dans un terminal alors que join_docker.bash echouait dans
     un autre.

0.5  Affichage graphique (si la fenetre turtlesim ne s'ouvre pas) :
     sur la machine HOTE, hors du conteneur :
       xhost +local:docker
     dans le conteneur, verifier que la variable n'est pas vide :
       echo $DISPLAY


===============================================================================
ETAPE 1 - CREER LE PAQUET
===============================================================================

   cd ~/robmob_ws/src
   ros2 pkg create --build-type ament_cmake --license Apache-2.0 my_teleop_joy_node

Signification des options :
 - ros2 pkg create            : cree le squelette d'un paquet ROS 2
 - --build-type ament_cmake   : paquet C++ compile avec CMake
                                (ament_python pour un paquet Python)
 - --license Apache-2.0       : licence ecrite dans package.xml
 - my_teleop_joy_node         : nom du paquet (et du dossier)

Astuce : ajouter "--dependencies rclcpp sensor_msgs geometry_msgs"
pre-remplit package.xml et CMakeLists.txt.

Structure finale attendue :

   my_teleop_joy_node/
   |-- CMakeLists.txt
   |-- package.xml
   |-- launch/
   |   `-- controleur.launch.py
   `-- src/
       `-- controleur_tortue.cpp

   mkdir -p ~/robmob_ws/src/my_teleop_joy_node/launch


===============================================================================
ETAPE 2 - EXPLORER LA MANETTE (joy_linux)
===============================================================================

Installer si besoin :
   sudo apt install ros-$ROS_DISTRO-joy-linux

Verifier que la manette est detectee :
   ls /dev/input/js*
   (Dans Docker, le conteneur doit etre lance avec --device /dev/input/js0
    ou avec -v /dev/input:/dev/input)

Lancer le noeud :
   ros2 run joy_linux joy_linux_node

Dans un autre terminal :
   ros2 node info /joy_linux_node      -> topics publies / ecoutes
   ros2 topic echo /joy                -> valeurs en direct
   ros2 topic info /joy                -> type du message
   ros2 topic hz /joy                  -> frequence

   Dans le message /joy :
     axes[]    : joysticks et gachettes, entre -1.0 et 1.0
     buttons[] : boutons, 0 ou 1
   -> Bouger chaque joystick pour savoir quel indice correspond a quoi.

Parametres du noeud :
   ros2 param list /joy_linux_node
   ros2 param get  /joy_linux_node dev
   ros2 param describe /joy_linux_node deadzone
   ros2 param dump /joy_linux_node

   dev              : peripherique de la manette (defaut /dev/input/js0)
   deadzone         : zone morte des joysticks   (defaut 0.05)
   autorepeat_rate  : republication en Hz quand rien ne bouge (defaut 20.0)
   coalesce_interval: regroupement des evenements (defaut 0.001)

   Changer un parametre au lancement :
   ros2 run joy_linux joy_linux_node --ros-args -p dev:=/dev/input/js1


===============================================================================
ETAPE 3 - LE CODE DU NOEUD : src/controleur_tortue.cpp
===============================================================================

#include <memory>

#include "rclcpp/rclcpp.hpp"
#include "sensor_msgs/msg/joy.hpp"
#include "geometry_msgs/msg/twist.hpp"

using std::placeholders::_1;

class Controleur : public rclcpp::Node
{
public:
  Controleur() : Node("controleur")
  {
    sub_ = create_subscription<sensor_msgs::msg::Joy>(
      "joy", 10, std::bind(&Controleur::joy_callback, this, _1));
    pub_ = create_publisher<geometry_msgs::msg::Twist>("/turtle1/cmd_vel", 10);

    RCLCPP_INFO(get_logger(), "En attente des messages sur /joy");
  }

private:
  void joy_callback(const sensor_msgs::msg::Joy & msg)
  {
    // Securite : eviter un crash si la manette a moins de 2 axes
    if (msg.axes.size() < 2) {
      RCLCPP_WARN_ONCE(get_logger(), "Message /joy avec moins de 2 axes");
      return;
    }

    geometry_msgs::msg::Twist twist;
    twist.linear.x  = 2.0 * msg.axes[1];   // joystick gauche haut/bas
    twist.angular.z = 2.0 * msg.axes[0];   // joystick gauche gauche/droite

    if (!msg.buttons.empty() && msg.buttons[0]) {
      twist.linear.x *= 2.0;               // bouton 0 = turbo
    }

    pub_->publish(twist);
  }

  rclcpp::Subscription<sensor_msgs::msg::Joy>::SharedPtr sub_;
  rclcpp::Publisher<geometry_msgs::msg::Twist>::SharedPtr pub_;
};

int main(int argc, char * argv[])
{
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<Controleur>());
  rclcpp::shutdown();
  return 0;
}

Explications :
 - create_subscription : on ECOUTE le topic "joy". A chaque message,
   joy_callback est appelee.
 - create_publisher    : on PUBLIE sur "/turtle1/cmd_vel", le topic
   ecoute par turtlesim.
 - Pas besoin de timer : joy_linux republie a 20 Hz (autorepeat_rate),
   donc la tortue recoit des commandes en continu. Sans nouveau message,
   turtlesim s'arreterait au bout d'environ 1 seconde.

Erreur deja rencontree : 2 programmes colles dans le meme fichier
(2 fonctions main, du code hors de la classe). Un fichier .cpp ne doit
contenir qu'UNE seule fonction main.


===============================================================================
ETAPE 4 - package.xml
===============================================================================

Entre <buildtool_depend> et <test_depend> :

  <buildtool_depend>ament_cmake</buildtool_depend>

  <depend>rclcpp</depend>
  <depend>sensor_msgs</depend>
  <depend>geometry_msgs</depend>

  <exec_depend>ros2launch</exec_depend>
  <exec_depend>turtlesim</exec_depend>
  <exec_depend>joy_linux</exec_depend>

Attention : il faut sensor_msgs (pour /joy), pas std_msgs.


===============================================================================
ETAPE 5 - CMakeLists.txt
===============================================================================

cmake_minimum_required(VERSION 3.8)
project(my_teleop_joy_node)

if(CMAKE_COMPILER_IS_GNUCXX OR CMAKE_CXX_COMPILER_ID MATCHES "Clang")
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

find_package(ament_cmake REQUIRED)
find_package(rclcpp REQUIRED)
find_package(sensor_msgs REQUIRED)
find_package(geometry_msgs REQUIRED)

# Executable "controleur" (c'est ce nom qu'on utilise dans ros2 run / launch)
add_executable(controleur src/controleur_tortue.cpp)
ament_target_dependencies(controleur rclcpp sensor_msgs geometry_msgs)

install(TARGETS controleur DESTINATION lib/${PROJECT_NAME})

# Installe le dossier launch (sinon ros2 launch ne trouve pas le fichier)
install(DIRECTORY
  launch
  DESTINATION share/${PROJECT_NAME}
)

ament_package()

Remarque : sur les versions de ROS 2 apres Jazzy, ament_target_dependencies
peut afficher un avertissement. Remplacement possible :
  target_link_libraries(controleur rclcpp::rclcpp
                        ${sensor_msgs_TARGETS} ${geometry_msgs_TARGETS})


===============================================================================
ETAPE 6 - LE FICHIER LAUNCH : launch/controleur.launch.py
===============================================================================

from launch import LaunchDescription
from launch_ros.actions import Node


def generate_launch_description():
    return LaunchDescription([
        # 1. Simulateur turtlesim
        Node(
            package='turtlesim',
            executable='turtlesim_node',
            name='turtlesim',
            output='screen',
        ),

        # 2. Lecture de la manette
        Node(
            package='joy_linux',
            executable='joy_linux_node',
            name='joy_linux_node',
            output='screen',
            parameters=[{
                'dev': '/dev/input/js0',
                'deadzone': 0.05,
                'autorepeat_rate': 20.0,
            }],
        ),

        # 3. Notre noeud : /joy -> /turtle1/cmd_vel
        Node(
            package='my_teleop_joy_node',
            executable='controleur',
            name='controleur',
            output='screen',
        ),
    ])

Points importants :
 - package=    : nom du paquet (celui de <name> dans package.xml)
 - executable= : nom donne dans add_executable du CMakeLists.txt
 - Le fichier doit s'appeler "controleur.launch.py" (attention a la
   faute de frappe "lauch") et etre dans le dossier launch/.


===============================================================================
ETAPE 7 - COMPILER
===============================================================================

   cd ~/robmob_ws
   colcon build --packages-select my_teleop_joy_node
   source install/setup.bash

 - Il faut recompiler apres CHAQUE modification (code, CMakeLists,
   package.xml, renommage ou ajout du fichier launch).
 - Il faut refaire "source install/setup.bash" dans CHAQUE nouveau
   terminal. Pour l'automatiser :
     echo "source ~/robmob_ws/install/setup.bash" >> ~/.bashrc

Les warnings suivants ne sont pas graves (dossier install absent au debut
de la compilation) :
   WARNING: The path '.../install/my_teleop_joy_node' in the environment
   variable AMENT_PREFIX_PATH doesn't exist
-> Ils disparaissent apres un "source install/setup.bash" et un nouveau build.


===============================================================================
ETAPE 8 - LANCER
===============================================================================

Option A - tout d'un coup avec le launch (un seul terminal) :
   ros2 launch my_teleop_joy_node controleur.launch.py
   -> Ctrl+C arrete les 3 noeuds.

Option B - noeud par noeud (3 terminaux, chacun avec le source) :
   ros2 run turtlesim turtlesim_node
   ros2 run joy_linux joy_linux_node
   ros2 run my_teleop_joy_node controleur

Test de turtlesim sans manette :
   ros2 run turtlesim turtle_teleop_key       (fleches du clavier)

Installer turtlesim si besoin :
   sudo apt install ros-$ROS_DISTRO-turtlesim


===============================================================================
COMMANDES UTILES
===============================================================================

   ros2 pkg list                         tous les paquets connus
   ros2 pkg list | grep turtle           chercher un paquet
   colcon list                           paquets du workspace (depuis ~/robmob_ws)
   ros2 pkg executables my_teleop_joy_node   executables d'un paquet
   ros2 pkg prefix turtlesim             ou est installe un paquet
   ros2 node list                        noeuds en cours d'execution
   ros2 topic list -t                    topics et leurs types
   ros2 topic echo /turtle1/cmd_vel      voir les vitesses envoyees
   rqt_graph                             graphe des noeuds et des topics

   Envoyer une vitesse a la main :
   ros2 topic pub --once /turtle1/cmd_vel geometry_msgs/msg/Twist \
     "{linear: {x: 2.0}, angular: {z: 1.0}}"


===============================================================================
DEPANNAGE
===============================================================================

"permission denied ... docker.sock"
   -> Etape 0.2 (groupe docker).

"Package 'xxx' not found"
   -> source install/setup.bash oublie, ou paquet non installe (apt install).

"file 'controleur.launch.py' was not found in the share directory"
   -> Verifier ce qui est installe :
        ls ~/robmob_ws/install/my_teleop_joy_node/share/my_teleop_joy_node/launch
      Verifier la source :
        ls ~/robmob_ws/src/my_teleop_joy_node/launch
      Causes : pas recompile apres renommage, fichier pas dans launch/,
      install(DIRECTORY launch ...) absent du CMakeLists.txt.
   -> Astuce : taper "ros2 launch my_teleop_joy_node " puis Tab Tab pour
      voir les fichiers launch reellement installes.

"executable 'controleur' not found"
   -> Le nom executable= du launch doit etre celui de add_executable.
        ros2 pkg executables my_teleop_joy_node

Rien sur /joy
   -> ls /dev/input/js* ; dans Docker, transmettre la manette au conteneur.

La tortue ne bouge pas avec le joystick gauche
   -> ros2 topic echo /joy, reperer les bons indices de axes[],
      puis les corriger dans controleur_tortue.cpp et recompiler.

La fenetre turtlesim ne s'ouvre pas (Docker)
   -> xhost +local:docker sur l'hote ; echo $DISPLAY dans le conteneur.

===============================================================================
