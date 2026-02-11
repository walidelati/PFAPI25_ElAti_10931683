#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <math.h>
#include <limits.h>
#include <stdint.h>

int columns = 0;
int lines = 0;
static bool is_initialized = false;

typedef struct {
    int id;
    long long distance;
}NodeHeap;

typedef struct {
    NodeHeap *heap;
    size_t size;
    size_t capacity;
}Heap;

typedef struct {
    int transition_cost;
    int n_airlineroutes;
    int n_id_destination[5];
    int cost_destination[5];
}ExhagonalCell;

ExhagonalCell *map = NULL;
int *visited_token_map = NULL;
int current_token = 0;
int *travel_token_map = NULL;
int travel_token = 0;
int *change_distance = NULL;
int *change_line = NULL;
long long *travel_distance= NULL;
bool *travel_passed_over = NULL;
NodeHeap *heap_array = NULL;
int *n_neighbors = NULL;


static int clamp (int x) {
    if (x < 0) return 0;
    if (x > 100) return 100;
    return x;
}

bool isValid (int x, int y) {
    if (0 <= x && x < columns && 0 <= y && y < lines) {
        return true;
    }else {
        return false;
    }
}

int Index (int x, int y) {
    int id = y * columns + x;
    return id;
}

int cellsNear (int x, int y, int n_cells_near[6]) {
    int count = 0;

    if (isValid(x - 1, y)){
        n_cells_near[count] = Index (x - 1, y);
        count ++;
    }
    if (isValid(x + 1, y)){
        n_cells_near[count] = Index (x + 1, y);
        count ++;
    }
    if (isValid(x, y - 1)){
        n_cells_near[count] = Index (x, y - 1);
        count ++;
    }
    if (isValid(x, y + 1)){
        n_cells_near[count] = Index (x, y + 1);
        count ++;
    }

    if (y % 2 == 0){
        if (isValid(x - 1, y - 1) == true) n_cells_near[count++] = Index(x - 1, y - 1);
        if (isValid(x - 1, y + 1)== true) n_cells_near[count++] = Index(x - 1, y + 1);
        }else{
        if (isValid(x + 1, y - 1) == true) n_cells_near[count++] = Index(x + 1, y - 1);
        if (isValid(x + 1, y + 1) == true) n_cells_near[count++] = Index(x + 1, y + 1);
    }
    return count;
}

static bool has_valid_air_routes (int cell_id) {
    ExhagonalCell *cell = &map[cell_id];
    for (int i=0; i < cell-> n_airlineroutes; i++) {
        if (cell-> n_id_destination[i] < 0) continue;
        if (cell -> cost_destination[i] > 0) return true;
    }
    return false;
}

void inizializeMap(int col, int lin) {
    if (col <= 0 || lin <= 0) {
        printf("KO\n");
        return;
    }
    size_t total_cells = (size_t)col * (size_t)lin;
    if (total_cells > SIZE_MAX / sizeof (ExhagonalCell)) {
        printf("KO\n");
        return;
    }
    ExhagonalCell *new_map= malloc(total_cells * sizeof(ExhagonalCell));
    if (new_map == NULL) {
        printf("KO\n");
        return;
    }
    if (map!=NULL){
        free (map);
        map = NULL;
    }
    map = new_map;
    columns = col;
    lines = lin;
    if (visited_token_map !=NULL) free(visited_token_map);
    visited_token_map = malloc (total_cells * sizeof(int));
    if (travel_token_map !=NULL) free(travel_token_map);
    travel_token_map = malloc (total_cells * sizeof(int));
    if (change_distance !=NULL) free(change_distance);
    change_distance = malloc (total_cells * sizeof(int));
    if (change_line !=NULL) free(change_line);
    change_line = malloc (total_cells * sizeof(int));
    if (travel_distance !=NULL) free(travel_distance);
    travel_distance = malloc (total_cells * sizeof(long long));
    if (travel_passed_over !=NULL) free(travel_passed_over);
    travel_passed_over = malloc (total_cells * sizeof(bool));
    if (heap_array != NULL) free(heap_array);
    heap_array = malloc (total_cells * 2* sizeof(NodeHeap));
    current_token = 0;
    travel_token = 0;
    for(size_t i = 0; i < total_cells; i++) {
        visited_token_map[i] = 0;
        travel_token_map[i]= 0;
        map[i].transition_cost= 1;
        map[i].n_airlineroutes = 0;
        for (int j = 0; j < 5; j++) {
            map[i].n_id_destination[j] = -1;
            map[i].cost_destination[j] = 0;
        }
    }
    is_initialized = true;
    printf ("OK\n");
    if (n_neighbors != NULL) free(n_neighbors);
    n_neighbors = malloc(total_cells * 6 * sizeof(int));
    for (int i = 0 ; i < total_cells; i++) {
        int cell_x = i % columns;
        int cell_y = i / columns;
        int near_cell[6];
        int n_cell = cellsNear(cell_x, cell_y, near_cell);
        for (int j = 0; j < 6; j++) {
            if (j < n_cell) {
                n_neighbors[i * 6 + j] = near_cell[j];
            } else {
                n_neighbors[i * 6 + j] = -1;
            }
        }
    }
}


bool heapPush (Heap *h, int id, long long distance) {
    if (h->size == h->capacity){
        size_t new_capacity;
        if (h->capacity == 0){
            new_capacity = 64;
        }else {
        if (h->capacity > SIZE_MAX / 2) return false;
        new_capacity = h->capacity * 2;
        }
        if (new_capacity > SIZE_MAX / sizeof(NodeHeap)) return false;
        NodeHeap *new_heap = realloc(h->heap, new_capacity *sizeof(NodeHeap));
        if(new_heap == NULL) return false;
        h->heap = new_heap;
        h->capacity = new_capacity;
    }
    h->heap[h->size].id = id;
    h->heap[h->size].distance  = distance;
    size_t daughter = h->size;
    h->size++;
    size_t parent;
    NodeHeap temp;
    while(daughter>0) {
        parent = (daughter-1)/2;
        if (h->heap[parent].distance <= h->heap[daughter].distance) break;
        temp = h->heap[parent];
        h->heap[parent] = h->heap[daughter];
        h->heap[daughter] = temp;
        daughter = parent;
    }
    return true;
}

NodeHeap heapPop(Heap *h){
    if (h->size == 0) {
        NodeHeap empty;
        empty.id = -1;
        empty.distance = 0;
        return empty;
    }
    NodeHeap min = h->heap[0];
    h->size--;
    if (h->size == 0) return min;
    size_t last_index = h->size;
    h->heap[0 ] = h->heap[last_index];
    size_t current = 0;
    while (1) {
        size_t current_left = 2 * current + 1;
        size_t current_right = 2 * current +2;
        size_t smallest = current;

        if (current_left < h->size && h->heap[current_left].distance < h->heap[smallest].distance ) {
            smallest = current_left;
        }
        if (current_right < h->size && h->heap[current_right].distance < h->heap[smallest].distance ) {
            smallest = current_right;
        }
        if (smallest == current) break;
        NodeHeap temp = h->heap[current];
        h->heap[current] = h->heap[smallest];
        h->heap[smallest] = temp;

        current = smallest;
    }
    return min;
}

void toggleAirRoute(int x1, int y1, int x2, int y2) {
    if (!is_initialized || map == NULL) {
        printf("KO\n");
        return;
        }
    if (isValid(x1, y1) != true || isValid(x2, y2) != true) {
        printf("KO\n");
        return;
    }
    if (x1 == x2 && y1 == y2) {
        printf("KO\n");
        return;
    }
    int IdDeparture = Index(x1, y1);
    int IdArrival = Index(x2, y2);
    ExhagonalCell *cell = &map[IdDeparture];

    for (int i = 0; i < cell -> n_airlineroutes; i++) {
        if (cell -> n_id_destination[i] == IdArrival) {
            cell -> n_id_destination[i] = cell -> n_id_destination[cell -> n_airlineroutes - 1];
            cell -> cost_destination[i] = cell -> cost_destination[cell -> n_airlineroutes - 1];
            cell -> n_airlineroutes--;

            printf("OK\n");
            return;
        }
    }
    if (cell->n_airlineroutes == 5) {
        printf("KO\n");
        return;
    }
    int new_cost;
    if (cell->n_airlineroutes == 0) {
        new_cost = cell->transition_cost;
    } else { 
        int sum = cell->transition_cost;
        for (int i = 0; i < cell->n_airlineroutes; i++) sum += cell->cost_destination[i];
        new_cost = sum / (cell->n_airlineroutes + 1);
    }
    new_cost = clamp(new_cost);


    int position = cell -> n_airlineroutes;
    cell->n_id_destination[position] = IdArrival;
    cell-> cost_destination[position] = new_cost;
    cell -> n_airlineroutes++;

printf("OK\n");
return;

}

void travelCost (int x1, int y1, int x2, int y2){
    if (is_initialized != true || map == NULL) {
        printf("-1\n");
        return;
        }
    if (isValid(x1, y1) != true || isValid(x2, y2) != true) {
        printf("-1\n");
        return;
    }
    int starter_cell = Index(x1,y1);
    int end_cell = Index( x2, y2);
    if (Index(x1, y1)==Index(x2, y2)) {
        printf("0\n");
        return;
    }
    size_t cell_tot = (size_t)columns * (size_t)lines;
    long long *distance = travel_distance;
    travel_token++;
    distance[starter_cell]= 0;
    travel_token_map[starter_cell] = travel_token;
    Heap h;
    h.heap = heap_array;
    h.capacity= cell_tot * 2;
    h.size=0;
    if (heapPush( &h, starter_cell, 0) != true) {
        printf("-1\n");
        return;
    }
    int choice;
    bool is_found = false;
    while (h.size > 0) {
        NodeHeap min_heap = heapPop(&h);
        if (min_heap.id == -1) break;
        if (min_heap.distance > distance[min_heap.id]) continue;
        choice = min_heap.id;
        if (choice == end_cell) {
            printf("%lld\n", min_heap.distance);
            is_found = true;
            break;
        }
        if (map[choice].transition_cost == 0 && !has_valid_air_routes(choice)) {
            continue;
        }
        long long new_distance;
        if (map[choice].transition_cost > 0) {
            int base_idx = choice * 6;
            for (int i = 0; i < 6; i++ ) {
                int id_cells_near = n_neighbors[base_idx + i];
                if (id_cells_near == -1) break;
                new_distance = distance[choice] + (long long)map[choice].transition_cost;
                if (travel_token_map[id_cells_near] != travel_token || new_distance < distance[id_cells_near]) {
                    distance[id_cells_near] = new_distance;
                    travel_token_map[id_cells_near] = travel_token;
                    heapPush(&h, id_cells_near, new_distance);
                }   
            }
        }
        for (int i = 0 ; i < map[choice].n_airlineroutes; i++) {
            int id_destination = map[choice].n_id_destination[i];
        
        int route_cost = map[choice].cost_destination[i];
        if (route_cost<= 0) continue;
        new_distance = distance[choice] + (long long)route_cost;

        if (travel_token_map[id_destination] != travel_token || new_distance < distance[id_destination]) {
        distance[id_destination] = new_distance;
        travel_token_map[id_destination] = travel_token;
        heapPush(&h, id_destination, new_distance);
        }
    }
}
    if (is_found !=true) printf("-1\n");
}

void changeCost (int x, int y, int v, int radius) {
    if (is_initialized != true|| map == NULL) {
        printf("KO\n");
        return;
    }
    if (v <-10 || v > 10) {
        printf("KO\n");
        return;
    }
    if (isValid(x, y) == false || radius <= 0) {
        printf("KO\n");
        return;
    }
    int *distance = change_distance;
    int *line = change_line;
    current_token++;
    int top = 0;
    int tail = 0;
    int start = Index(x, y);
    visited_token_map[start] = current_token;
    distance[start] = 0;
    line[tail++] = start;

    while (top < tail) {
        int current = line[top++];
        int d = distance[current];
        if (d >= radius) continue;
        double fraction = (double)(radius - d) / (double)radius;
        if (fraction < 0.0) fraction = 0.0;
        double scaled_delta =(double)v * fraction;
        int increment = (int)floor(scaled_delta);
        if (increment!= 0) {
        map[current].transition_cost = clamp(map[current].transition_cost + increment);
        for (int i = 0; i < map[current].n_airlineroutes; i++) {
            map[current].cost_destination[i] = clamp(map[current].cost_destination[i] + increment);
        }
        }
        int base_idx = current * 6;
        for (int i = 0; i < 6; i++) {
            int next = n_neighbors[base_idx +i];
            if (next == -1) break;

            if (visited_token_map[next] == current_token) continue;
            if (d + 1 < radius) {
                visited_token_map[next] = current_token;
                distance[next] = d + 1;
                line[tail++] = next;
            }
        }
    }
    printf("OK\n");
}

int main() {
    char comand[32];
    int x1, y1, x2, y2, v, raggio;
    int c, l;

    while (scanf("%31s", comand) == 1) {
        if (strcmp(comand, "init") == 0) {
            if (scanf("%d %d", &c, &l) != 2) 
            break;
            inizializeMap(c, l);
        } else if (strcmp(comand, "change_cost") == 0) {
            if (scanf("%d %d %d %d", &x1, &y1, &v, &raggio) != 4) break;
            changeCost (x1, y1, v, raggio);
        } else if (strcmp(comand, "toggle_air_route") == 0) {
            if (scanf("%d %d %d %d", &x1, &y1, &x2, &y2) != 4 ) break;
            toggleAirRoute(x1, y1, x2, y2);
        } else if (strcmp(comand, "travel_cost") ==0) {
            if (scanf("%d %d %d %d", &x1, &y1, &x2, &y2) != 4) break;
            travelCost(x1, y1, x2, y2);
        }
    }
    
return 0;
}