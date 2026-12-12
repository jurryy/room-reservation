#ifndef AUTH_H
#define AUTH_H

#define PASS_LEN 32 // fixed byte length for XOR-encoded passwords :)

typedef enum { ROLE_NONE = 0, ROLE_STAFF, ROLE_ADMIN } UserRole;

typedef struct {
  UserRole role;
  char name[30];
  char user[15];
  char pass[PASS_LEN]; // XOR-scrambled password para di kabasa si batman HAHAHAHAHA
} Staff;

// --- Session & Auth Functions ---

// sets current session role (pass ROLE_NONE to logout)
void setRole(UserRole role);
UserRole getRole(void);

// returns 1 if logged in as staff or admin, 0 if not
int isAuthed(void);

// scrambles plaintext password into out[PASS_LEN] using XOR magic for magic encryption password OoO
void encodePass(const char *plain, char out[PASS_LEN]);

// checks username & password against defaults and saved staff; writes display name to nameOut and returns role
UserRole authUser(const char *user, const char *pass, char *nameOut);

// creates and saves a new custom staff account (admin only; returns 1 on success, 0 if duplicate/invalid)
int addStaff(const char *name, const char *user, const char *pass);

// deletes a saved staff account by 0-based index (admin only; returns 1 on success)
int delStaff(int idx);

#endif