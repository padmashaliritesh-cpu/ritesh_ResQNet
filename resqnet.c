#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

struct Emergency
{
    int request_id;
    char person_name[50];
    char emergency_type[50];
    int priority; /* 1 Critical, 2 High, 3 Medium, 4 Low */
    struct Emergency *next;
};

struct Resource
{
    int resource_id;
    char resource_name[50];
    int available; /* number of units free */
    struct Resource *next;
};

struct Emergency *pending = NULL;   /* priority queue (sorted linked list) */
struct Emergency *processed = NULL; /* processed requests, in order */
struct Resource *resources = NULL;

/* ---------- input helpers ---------- */

void readString(const char *prompt, char *out, int size)
{
    int ch;

    do
    {
        printf("%s", prompt);
        if (fgets(out, size, stdin) == NULL)
            exit(0);
        if (strchr(out, '\n') == NULL)
            while ((ch = getchar()) != '\n' && ch != EOF)
                ;
        out[strcspn(out, "\n")] = '\0';
    } while (out[0] == '\0');
}

int readInt(const char *prompt, int min, int max)
{
    char line[32], extra;
    int value;

    while (1)
    {
        readString(prompt, line, sizeof line);
        if (sscanf(line, "%d %c", &value, &extra) == 1 &&
            value >= min && value <= max)
            return value;
        printf("Invalid input, try again.\n");
    }
}

const char *priorityName(int priority)
{
    const char *names[] = {"CRITICAL", "HIGH", "MEDIUM", "LOW"};
    return names[priority - 1];
}

/* ---------- emergency module ---------- */

/* Insert after all requests of same or higher urgency, so equal priority is FIFO */
void enqueue(struct Emergency *node)
{
    struct Emergency **link = &pending;

    while (*link != NULL && (*link)->priority <= node->priority)
        link = &(*link)->next;

    node->next = *link;
    *link = node;
}

void registerEmergency(void)
{
    struct Emergency *node = malloc(sizeof *node);

    if (node == NULL)
    {
        printf("Memory allocation failed!\n");
        return;
    }

    node->request_id = readInt("Enter Request ID: ", 1, 1000000);
    readString("Enter Person Name: ", node->person_name, sizeof node->person_name);
    readString("Enter Emergency Type: ", node->emergency_type, sizeof node->emergency_type);
    printf("Select Priority:\n1. Critical\n2. High\n3. Medium\n4. Low\n");
    node->priority = readInt("Enter Priority: ", 1, 4);

    enqueue(node);
    printf("Emergency Registered Successfully!\n");
}

void printList(struct Emergency *node)
{
    printf("%-6s %-20s %-20s %s\n", "ID", "Person", "Emergency", "Priority");
    for (; node != NULL; node = node->next)
        printf("%-6d %-20s %-20s %s\n", node->request_id, node->person_name,
               node->emergency_type, priorityName(node->priority));
}

void displayPending(void)
{
    if (pending == NULL)
        printf("No pending emergencies.\n");
    else
        printList(pending);
}

/* ---------- resource module ---------- */

void registerResource(void)
{
    struct Resource *node = malloc(sizeof *node);
    struct Resource **link = &resources;

    if (node == NULL)
    {
        printf("Memory allocation failed!\n");
        return;
    }

    node->resource_id = readInt("Resource ID: ", 1, 1000000);
    readString("Resource Name: ", node->resource_name, sizeof node->resource_name);
    node->available = readInt("Availability: ", 0, 1000);
    node->next = NULL;

    while (*link != NULL)
        link = &(*link)->next;
    *link = node;

    printf("Resource Registered Successfully!\n");
}

void displayResources(void)
{
    struct Resource *r;
    int found = 0;

    for (r = resources; r != NULL; r = r->next)
    {
        if (r->available > 0)
        {
            if (!found)
                printf("%-6s %-20s %s\n", "ID", "Resource", "Available");
            printf("%-6d %-20s %d\n", r->resource_id, r->resource_name, r->available);
            found = 1;
        }
    }
    if (!found)
        printf("No resources available.\n");
}

/* ---------- allocation module ---------- */

void toLower(const char *src, char *dest)
{
    while (*src)
        *dest++ = (char)tolower((unsigned char)*src++);
    *dest = '\0';
}

/* Predefined compatibility rules */
int isCompatible(const char *emergency, const char *resource)
{
    const char *rules[][2] = {
        {"accident", "ambulance"},
        {"medical", "ambulance"},
        {"medical", "doctor"},
        {"fire", "fire engine"},
        {"food", "food kit"},
        {"rescue", "rescue team"}};
    char e[50], r[50];
    int i, known = 0;
    int count = sizeof rules / sizeof rules[0];

    toLower(emergency, e);
    toLower(resource, r);

    for (i = 0; i < count; i++)
    {
        if (strstr(e, rules[i][0]) != NULL)
        {
            known = 1;
            if (strstr(r, rules[i][1]) != NULL)
                return 1;
        }
    }
    return !known; /* unlisted emergency types can use any resource */
}

/* Linear search for an available, compatible resource */
struct Resource *findResource(const char *emergency)
{
    struct Resource *r;

    for (r = resources; r != NULL; r = r->next)
        if (r->available > 0 && isCompatible(emergency, r->resource_name))
            return r;
    return NULL;
}

void processEmergency(void)
{
    struct Emergency *e = pending;
    struct Emergency **link = &processed;
    struct Resource *r;

    if (e == NULL)
    {
        printf("No pending emergencies.\n");
        return;
    }

    r = findResource(e->emergency_type);
    if (r == NULL)
    {
        printf("No suitable resource for Request %d (%s). It stays pending.\n",
               e->request_id, e->emergency_type);
        return;
    }

    r->available--;
    pending = e->next;
    e->next = NULL;
    while (*link != NULL)
        link = &(*link)->next;
    *link = e;

    printf("========================================\n");
    printf(" EMERGENCY PROCESSING\n");
    printf("========================================\n");
    printf("Request ID: %d\n", e->request_id);
    printf("Person: %s\n", e->person_name);
    printf("Emergency: %s\n", e->emergency_type);
    printf("Priority: %s\n", priorityName(e->priority));
    printf("Allocated Resource: %s\n", r->resource_name);
    printf("Emergency Processed Successfully!\n");
    printf("========================================\n");
}

/* ---------- report ---------- */

void displayReport(void)
{
    if (processed == NULL)
    {
        printf("No emergencies processed yet.\n");
        return;
    }
    printf("Processed Emergencies:\n");
    printList(processed);
}

/* ---------- cleanup and menu ---------- */

void freeAll(void)
{
    struct Emergency *lists[2], *e;
    struct Resource *r;
    int i;

    lists[0] = pending;
    lists[1] = processed;
    for (i = 0; i < 2; i++)
    {
        while (lists[i] != NULL)
        {
            e = lists[i];
            lists[i] = e->next;
            free(e);
        }
    }
    while (resources != NULL)
    {
        r = resources;
        resources = r->next;
        free(r);
    }
}

int main(void)
{
    int choice;

    do
    {
        printf("\n========================================\n");
        printf(" RESQNET\n");
        printf(" EMERGENCY RESOURCE ALLOCATION\n");
        printf("========================================\n");
        printf("1. Register Emergency\n");
        printf("2. Display Pending Emergencies\n");
        printf("3. Register Resources\n");
        printf("4. Display Available Resources\n");
        printf("5. Process Next Emergency\n");
        printf("6. Display Emergency Report\n");
        printf("7. Exit\n");
        choice = readInt("Enter Your Choice: ", 1, 7);

        switch (choice)
        {
        case 1:
            registerEmergency();
            break;
        case 2:
            displayPending();
            break;
        case 3:
            registerResource();
            break;
        case 4:
            displayResources();
            break;
        case 5:
            processEmergency();
            break;
        case 6:
            displayReport();
            break;
        case 7:
            printf("Exiting RESQNET.\n");
            break;
        }
    } while (choice != 7);

    freeAll();
    return 0;
}