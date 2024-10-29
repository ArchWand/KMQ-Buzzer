#include <digitalWriteFast.h>
#include <SerialCommands.h>

// Constants
#define BUFLEN    64
#define NUM_TEAMS  5
// Points gained or lost after a round
#define WIN_POINTS 1
#define LOSE_POINTS 0

// Windows: "\r\n"
// Linux: "\n"
// MacOS: "\r"
#define EOL "\n"

// Values for the digital pins to read button presses and switch LEDs
#define PRESSED LOW
#define LED_OFF LOW
#define LED_ON HIGH

// Pinouts
#define BUTTON1  2
#define BUTTON2  3
#define BUTTON3  4
#define BUTTON4  5
#define BUTTON5  6
#define LED1     8
#define LED2     9
#define LED3    10
#define LED4    11
#define LED5    12

// Buffer for incoming commands
char cmd_buf[BUFLEN];
SerialCommands cmds(&Serial, cmd_buf, sizeof(cmd_buf), EOL, " ");

// Arrays for team data
char teams[NUM_TEAMS][BUFLEN] = { "Team 1", "Team 2", "Team 3", "Team 4", "Team 5" };
int points[NUM_TEAMS];
const int leds[5] = {LED1, LED2, LED3, LED4, LED5};

// The team number that pressed the buzzer first for this round. 0 indicates no press.
int buzzed = 0;
int prev_buzzed = 0;

// Handy macros and forward declarations
#define fprint(a) GetSerial()->print(F(a))
#define fprintln(a) GetSerial()->println(F(a))
#define vprint(a) GetSerial()->print(a)
#define vprintln(a) GetSerial()->println(a)
// Helpers
void reset();
int get_buzzer();
int set_name(int team_num, char *name, SerialCommands* sender);

// Command functions
void cmd_help(SerialCommands* sender);
void cmd_team(SerialCommands* sender);
void cmd_teams(SerialCommands* sender);
void cmd_start(SerialCommands* sender);
void cmd_win(SerialCommands* sender);
void cmd_lose(SerialCommands* sender);
void cmd_leaderboard(SerialCommands* sender);
void cmd_buzzed_team(SerialCommands* sender);
// Command objects
SerialCommand cmd_help_("help", cmd_help);
SerialCommand cmd_h_("h", cmd_help);
SerialCommand cmd_team_("team", cmd_team);
SerialCommand cmd_teams_("teams", cmd_teams);
SerialCommand cmd_start_("start", cmd_start);
SerialCommand cmd_reset_("reset", cmd_start);
SerialCommand cmd_s_("s", cmd_start);
SerialCommand cmd_r_("r", cmd_start);
SerialCommand cmd_win_("win", cmd_win);
SerialCommand cmd_lose_("lose", cmd_lose);
SerialCommand cmd_w_("w", cmd_win);
SerialCommand cmd_l_("l", cmd_lose);
SerialCommand cmd_leaderboard_("leaderboard", cmd_leaderboard);
SerialCommand cmd_lb_("lb", cmd_leaderboard);
SerialCommand cmd_buzzed_team_("buzzed", cmd_buzzed_team);
SerialCommand cmd_b_("b", cmd_buzzed_team);

void setup() {
  Serial.begin(57600);
  cmds.fprintln("Starting...");

  // Button inputs
  pinMode(BUTTON1, INPUT);
  pinMode(BUTTON2, INPUT);
  pinMode(BUTTON3, INPUT);
  pinMode(BUTTON4, INPUT);
  pinMode(BUTTON5, INPUT);
  // LED outputs
  pinMode(LED1, OUTPUT);
  pinMode(LED2, OUTPUT);
  pinMode(LED3, OUTPUT);
  pinMode(LED4, OUTPUT);
  pinMode(LED5, OUTPUT);

  // Serial commands
  cmds.AddCommand(&cmd_help_);
  cmds.AddCommand(&cmd_h_);
  cmds.AddCommand(&cmd_team_);
  cmds.AddCommand(&cmd_teams_);
  cmds.AddCommand(&cmd_start_);
  cmds.AddCommand(&cmd_reset_);
  cmds.AddCommand(&cmd_s_);
  cmds.AddCommand(&cmd_r_);
  cmds.AddCommand(&cmd_win_);
  cmds.AddCommand(&cmd_lose_);
  cmds.AddCommand(&cmd_w_);
  cmds.AddCommand(&cmd_l_);
  cmds.AddCommand(&cmd_leaderboard_);
  cmds.AddCommand(&cmd_lb_);
  cmds.AddCommand(&cmd_buzzed_team_);
  cmds.AddCommand(&cmd_b_);

  cmds.fprintln("Started");
}

void loop() {
  buzzed = get_buzzer();
  if (buzzed && !prev_buzzed) {
    prev_buzzed = buzzed;
    digitalWrite(leds[buzzed-1], LED_ON);
    cmds.fprint("Team #");
    cmds.vprint(buzzed);
    cmds.fprintln(" pressed their button!");
  }
	cmds.ReadSerial();
}

// Helper functions

void reset() {
  digitalWrite(leds[buzzed-1], LED_OFF);
  buzzed = 0;
  prev_buzzed = 0;
}

int get_buzzer() {
  int b = buzzed;
  if (!(b)) {
    int b1 = digitalReadFast(BUTTON1);
    int b2 = digitalReadFast(BUTTON2);
    int b3 = digitalReadFast(BUTTON3);
    int b4 = digitalReadFast(BUTTON4);
    int b5 = digitalReadFast(BUTTON5);
    if (b1 == PRESSED) b = 1;
    if (b2 == PRESSED) b = 2;
    if (b3 == PRESSED) b = 3;
    if (b4 == PRESSED) b = 4;
    if (b5 == PRESSED) b = 5;
  }
  return b;
}

// Takes the team number, from 1 to NUM_TEAMS, and a null-terminated name. Takes an SC pointer for error printing.
int set_name(int team_num, char *name, SerialCommands* sender) {
  if (team_num <= 0 || team_num > NUM_TEAMS) {
    sender->fprint("Please give a team number from 1 to ");
    sender->vprint(NUM_TEAMS);
    sender->fprintln(".");
    return -1;
  }
  size_t len = strlen(name);
  if (len >= BUFLEN) {
    sender->fprint("Team name may not be longer than ");
    sender->vprint(BUFLEN-1);
    sender->fprintln("characters.");
    return -2;
  }
  strncpy(teams[team_num-1], name, len+1);
  sender->fprint("Team #");
  sender->vprint(team_num);
  sender->fprint(": ");
  sender->vprintln(name);
  return 0;
}

void swap(int &a, int &b) {
  int t = a;
  a = b;
  b = t;
}

// Takes an array to return, placing the unique elements of points in decreasing order inside.
void get_sorted_points(int pts[NUM_TEAMS]) {
  // Copy points
  memcpy(pts, points, NUM_TEAMS*sizeof(int));

  // Sort
  for (int i = 0; i < NUM_TEAMS; i++) {
    for (int j = i+1; j < NUM_TEAMS; j++) {
      if (pts[i] < pts[j]) {
        swap(pts[i], pts[j]);
      }
    }
  }

  // Remove duplicates
  int n = 1;
  for (int i = 1; i < NUM_TEAMS; i++) {
      if (pts[i] != pts[i-1]) {
        pts[n++] = pts[i];
      }
  }
  // Set rest of the elements to -1
  for (int i = n; i < NUM_TEAMS; i++) {
    pts[i] = -1;
  }
}

// Takes a sorted points array and an array of arrays to return, placing each team at its correct rank.
void build_leaderboard(int pts[NUM_TEAMS], int lb[NUM_TEAMS][NUM_TEAMS]) {
  for (int i = 0; i < NUM_TEAMS; i++) {
    if (pts[i] == -1) break;
    int n = 0;
    for (int team = 1; team <= NUM_TEAMS; team++) {
      int t = team-1;
      if (pts[i] == points[t]) {
        lb[i][n++] = team;
      }
    }
  }
}

// Command declarations

// `help`, `h`
// Prints this help.
void cmd_help(SerialCommands* sender) {
  sender->fprintln(
    "    `help`, `h`\n"
    "    Prints this help.\n"
    "\n"
    "    `team i name`\n"
    "    Set the name of team #`i` (1-indexed) to `name`.\n"
    "\n"
    "    `team name1 name2 ... nameN`\n"
    "    Set the names of the first N teams.\n"
    "\n"
    "    `start`, `reset`, `s`, `r`\n"
    "    Resets the buzzer and blocks until a button is pressed.\n"
    "\n"
    "    `win [i [pts]]`, `w`\n"
    "    Increases the points of the team that pressed the buzzer (or team i, if\n"
    "    given) by WIN_POINTS (or by pts, if team is given). Resets the buzzers.\n"
    "\n"
    "    `lose [i [pts]]`, `l`\n"
    "    Decreases the points of the team that pressed the buzzer (or team i, if\n"
    "    given) by LOSE_POINTS (or by pts, if team is given). Resets the buzzers.\n"
    "\n"
    "    `leaderboard`, `lb`\n"
    "    Shows the rankings of every team.\n"
    "\n"
    "    `buzzed`, `b`\n"
    "    Shows which team buzzed\n"
    "\n"
  );
}

// `team i name`
// Set the name of team #`i` (1-indexed) to `name`.
void cmd_team(SerialCommands* sender) {
  // Get the team number
  char *team_num_buf = sender->Next();
  int team_num = atoi(sender->Next());
  if (!team_num_buf) {
    sender->fprintln("Please specify a team number.");
  }

  // Get the team name
  char *name = sender->Next();
  if (!name) {
    sender->fprintln("Please specify a valid team name.");
  }

  // Set the team name. Error handling not needed when setting only one team.
  set_name(team_num, name, sender);
}

// `team name1 name2 ... nameN`
// Set the names of the first N teams.
void cmd_teams(SerialCommands* sender) {
  sender->fprintln("Naming teams...");
  for (int i = 1; i <= NUM_TEAMS && !(set_name(i, sender->Next(), sender)); i++);
}

// `start`, `reset`, `s`, `r`
// Resets the buzzer and blocks until a button is pressed.
void cmd_start(SerialCommands* sender) {
  reset();
}

// `win [i [pts]]`, `w`
// Increases the points of the team that pressed the buzzer (or team i, if
// given) by WIN_POINTS (or by pts, if team is given). Resets the buzzers.
void cmd_win(SerialCommands* sender) {
  // Defaults
  int t = buzzed-1;
  int pts = WIN_POINTS;

  // Check if optional arguments were provided
  char *buf = sender->Next();
  if (buf) {
    t = atoi(buf);
    char *buf = sender->Next();
    if (buf) {
      pts = atoi(buf);
    }
  }

  // Add the points and reset the buzzer
  if (t < 0) return;
  points[t] += pts;
  reset();
}

// `lose [i [pts]]`, `l`
// Decreases the points of the team that pressed the buzzer (or team i, if
// given) by LOSE_POINTS (or by pts, if team is given). Resets the buzzers.
void cmd_lose(SerialCommands* sender) {
  // Defaults
  int t = buzzed-1;
  int pts = WIN_POINTS;

  // Check if optional arguments were provided
  char *buf = sender->Next();
  if (buf) {
    t = atoi(buf);
    char *buf = sender->Next();
    if (buf) {
      pts = atoi(buf);
    }
  }

  // Subtract the points and reset the buzzer
  if (t < 0) return;
  points[t] -= pts;
  reset();
}

// `leaderboard`, `lb`
// Shows the rankings of every team.
void cmd_leaderboard(SerialCommands* sender) {
  int sorted_points[NUM_TEAMS] = {0};
  get_sorted_points(sorted_points);
  int leaderboard[NUM_TEAMS][NUM_TEAMS] = {0};
  build_leaderboard(sorted_points, leaderboard);
  for (int place = 1; place <= NUM_TEAMS; place++) {
    int p = place-1;
    for (int i = 0; i < NUM_TEAMS; i++) {
      int team = leaderboard[p][i];
      if (!team) { continue; }
      int t = team-1;
      sender->vprint(place);
      sender->fprint(". Team #");
      sender->vprint(team);
      sender->fprint(" ");
      sender->vprint(teams[t]);
      sender->fprint(": ");
      sender->vprint(points[t]);
      sender->fprintln(" points");
    }
  }
}

// `buzzed`, `b`
// Shows which team buzzed
void cmd_buzzed_team(SerialCommands* sender) {
  sender->fprint("Team #");
  sender->vprint(buzzed);
  sender->fprint(" ");
  sender->vprint(teams[buzzed-1]);
}
