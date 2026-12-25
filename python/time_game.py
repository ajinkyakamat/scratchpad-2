# Source - https://codereview.stackexchange.com/q/301300
# Posted by coder, modified by community. See post 'Timeline' for change history
# Retrieved 2026-02-11, License - CC BY-SA 4.0

import pygame
import math
import json
import os
import glob
import random

from dataclasses import dataclass
import itertools
import typing

@dataclass
class Vector2:
    
    x : float
    y : float

    def __add__(self, other: 'Vector2') -> 'Vector2':
        return Vector2(
            self.x + other.x,
            self.y + other.y
        )
    
    def __sub__(self, other: 'Vector2') -> 'Vector2':
        return Vector2(
            self.x - other.x,
            self.y - other.y
        )

    def __mul__(self, other: float | int) -> 'Vector2':
        return Vector2(other * self.x, other * self.y)

    def __rmul__(self, other: float | int) -> 'Vector2':
        return self.__rmul__(other)


class Shape(typing.Protocol):
    def translate(self, offset: Vector2):
        ...

class HorizontalLine(Shape):

    def __init__(self, start_position : Vector2, end_position : Vector2):
        self.__start_position = start_position
        self.__distance = end_position

    @property
    def start_position(self) -> Vector2:
        return self.__start_position

    @property
    def distance(self) -> Vector2:
        return self.__distance

    def translate(self, offset: Vector2):
        self.__start_position = self.__start_position + offset
        self.__distance = self.__distance + offset

class VerticalLine(Shape):
    pass

class Circle(Shape):
    pass

class Point(Shape):
    pass


@dataclass
class CollisionImpulse:
    direction : float
    magnitude : float
    origin : Vector2

class CollisionDetector:
    
    def collide(self, obj_1, obj_2) -> CollisionImpulse | None:

        match (obj_1, obj_2) :
            case (HorizontalLine(), VerticalLine()):
                return self.__collide_horizontal_line_vertical_line(obj_1, obj_2)
            case (VerticalLine(), HorizontalLine()):
                return self.__collide_horizontal_line_vertical_line(obj_2, obj_1)
            case (Point(), Point()):
                return self.__collide_point_point(obj_1, obj_2)
            case (Point(), Circle()):
                return self.__collide_point_circle(obj_1, obj_2)
            case (Circle(), Point()):
                return self.__collide_point_circle(obj_2, obj_1)
            case (HorizontalLine(), Circle()):
                return self.__collide_horizontal_line_circle(obj_1, obj_2)
            case (Circle(), HorizontalLine()):
                return self.__collide_horizontal_line_circle(obj_2, obj_1)
            case (VerticalLine(), Circle()):
                return self.__collide_vertical_line_circle(obj_1, obj_2)
            case (Circle(), VerticalLine()):
                return self.__collide_vertical_line_circle(obj_2, obj_1)
            case (HorizontalLine(), Point()):
                return self.__collide_horizontal_line_point(obj_1, obj_2)
            case (Point(), HorizontalLine()):
                return self.__collide_horizontal_line_point(obj_2, obj_1)
            case (VerticalLine(), Point()):
                return self.__collide_vertical_line_point(obj_1, obj_2)
            case (Point(), VerticalLine()):
                return self.__collide_vertical_line_point(obj_2, obj_1)
            case (Circle(), Circle()):
                return self.__collide_circle_circle(obj_2, obj_1)
            case  _:
                raise NotImplementedError(f'Collision between objects of type {type(obj_1)} and {type(obj_2)} is not implemented')

    def __collide_horizontal_line_point(self, horizontal_line: HorizontalLine, point : Point) -> CollisionImpulse | None:
        raise NotImplementedError(f'Collision between objects of type HorizontalLine and Point is not implemented')

    def __collide_vertical_line_point(self, vertical_line: VerticalLine, point : Point) -> CollisionImpulse | None:
        raise NotImplementedError(f'Collision between objects of type VerticalLine and Point is not implemented')    

    def __collide_horizontal_line_circle(self, horizontal_line: HorizontalLine, circle : Circle) -> CollisionImpulse | None:
        raise NotImplementedError(f'Collision between objects of type HorizontalLine and Circle is not implemented')

    def __collide_vertical_line_circle(self, vertical_line: VerticalLine, circle : Circle) -> CollisionImpulse | None:
        raise NotImplementedError(f'Collision between objects of type VerticalLine and Circle is not implemented')    

    def __collide_point_circle(self, point: Point, circle : Circle) -> CollisionImpulse | None:
        raise NotImplementedError(f'Collision between objects of type Point and Circle is not implemented')

    def __collide_horizontal_line_vertical_line(self, horizontal_line: HorizontalLine, vertical_line : VerticalLine) -> CollisionImpulse | None:
        raise NotImplementedError(f'Collision between objects of type HorizontalLine and VerticalLine is not implemented')

    def __collide_point_point(self, point_1: Point, point_2: Point) -> CollisionImpulse | None:
        raise NotImplementedError(f'Collision between objects of type Point and Point is not implemented')

    def __collide_circle_circle(self, circle_1: Circle, circle_2: Circle) -> CollisionImpulse| None:
        raise NotImplementedError(f'Collision between objects of type Circle and Circle is not implemented')

class DisplayDevice:

    def render(self, shapes : list[Shape]):
        pass

class Gun:
    pass

class Key:
    pass

class Ammo:
    pass

@dataclass
class Inventory:
    guns : list[Gun]
    keys : list[Key]
    ammo : list[Ammo]


@dataclass
class Player:
    shape : Circle
    alive : bool
    inventory : Inventory

class Move:
    pass

class Fire:
    pass

Input = Move | Fire

class InputDevice:

    def pop(self) -> Input | None:
        return None

class Game:

    def __init__(self):
        
        self.__collision_detector = CollisionDetector()
        self.__player = Player()

        self.__entities = [self.__player]

    def is_running(self) -> bool:
        return False

    def step(self, input :Input):

        match input:
            case Move():
                pass
            case Fire():
                pass
            case None:
                pass
            case _:
                raise TypeError(f'Input of type {type(input)} is not supported')

        for entity_1, entity_2 in itertools.combinations(self.__entities, self.__entities):
            
            if entity_1 is entity_2:
                continue

            collision = self.__collision_detector.collide(entity_1.shape, entity_2.shape)

            if collision is not None:
                pass
                # do physics

        
        

    def shapes(self) -> list[Shape]:

        shapes = [self.__player.shape]
        shapes.extend(entity.shape for entity in self.__entities)
         
        return shapes

def main():

    game = Game()
    display = DisplayDevice()
    input = InputDevice()

    while game.is_running():
        
        input = input.pop()
        game.step(input)

        shapes = game.shapes()
        display.render(shapes)


class PlayerOld:
    def __init__(
        self,
        pos,
        inventory=[False, False, 0, 0],
        radius=20,
        color=(0, 0, 0),
        input_history=None,
        world_doors=[[], []],
    ):
        self.pos = tuple(pos)
        self.start_pos = tuple(pos)
        self.radius = radius
        self.color = color
        self.alive = True

        self.world_doors = world_doors
        self.world_doors_lines = [
            [line for line, state in self.world_doors[0]],
            [line for line, state in self.world_doors[1]],
        ]
        self.has_gun = inventory[0]
        self.has_keys = inventory[1]
        self.item_id = inventory[2]
        self.ammo = inventory[3]

        self.starting_inventory = list(inventory)

        self.input_history = input_history if input_history is not None else []

    def draw(self, surface, offset=(0, 0)):
        ox, oy = offset
        pygame.draw.circle(
            surface, self.color, (self.pos[0] + ox, self.pos[1] + oy), self.radius
        )

    def move(self, shoot, unlock, move, direction_degrees, distance, record=False):
        radians = math.radians(direction_degrees)
        dx = distance * math.cos(radians)
        dy = distance * math.sin(radians)
        if shoot and self.has_gun and self.ammo > 0:
            self.ammo -= 1
            print("Bang! Ammo left:", self.ammo)
        if unlock and self.has_keys:
            door_touching = self.collide_with_lines_x(self.world_doors_lines[0])
            if door_touching:
                index = self.world_doors_lines[0].index(door_touching)
                door = self.world_doors[0][index]
                pos, is_open = door
                self.world_doors[0][index] = (pos, not is_open)
            else:
                door_touching = self.collide_with_lines_y(self.world_doors_lines[1])
                if door_touching:
                    index = self.world_doors_lines[1].index(door_touching)
                    door = self.world_doors[1][
                        index
                    ]
                    pos, is_open = door
                    self.world_doors[1][
                        index
                    ] = (pos, not is_open)

        if move:
            self.pos = (int(self.pos[0] + dx), int(self.pos[1] + dy))

        if record:
            self.input_history.append(
                (shoot, unlock, move, direction_degrees, distance)
            )

    def get_input_history(self):
        return self.input_history

    def save_input_history(self, filepath):
        data = {
            "starting_color": self.color,
            "starting_inventory": self.starting_inventory,
            "start_pos": self.start_pos,
            "inputs": self.input_history,
        }
        with open(filepath, "w") as f:
            json.dump(data, f)

    def collide_with_player(self, other_player):
        distance = math.hypot(
            self.pos[0] - other_player.pos[0], self.pos[1] - other_player.pos[1]
        )
        return distance < (self.radius + other_player.radius)

    def resolve_player_collision(self, other_player):
        dx = self.pos[0] - other_player.pos[0]
        dy = self.pos[1] - other_player.pos[1]
        distance = math.hypot(dx, dy)
        min_dist = self.radius + other_player.radius
        if distance < min_dist and distance != 0:
            overlap = min_dist - distance
            move_x = dx / distance * (overlap / 2)
            move_y = dy / distance * (overlap / 2)
            self.pos = (int(self.pos[0] + move_x), int(self.pos[1] + move_y))
            other_player.pos = (
                int(other_player.pos[0] - move_x),
                int(other_player.pos[1] - move_y),
            )

    def collide_with_point(self, point):
        px, py = point
        distance = math.hypot(self.pos[0] - px, self.pos[1] - py)
        return distance < self.radius

    def resolve_point_collision(self, point):
        px, py = point
        dx = self.pos[0] - px
        dy = self.pos[1] - py
        distance = math.hypot(dx, dy)
        if distance < self.radius:
            overlap = self.radius - distance
            move_x = dx / distance * overlap
            move_y = dy / distance * overlap
            self.pos = (int(self.pos[0] + move_x), int(self.pos[1] + move_y))

    def collide_with_line_x(self, x, y1, y2):
        if self.pos[0] + self.radius < x or self.pos[0] - self.radius > x:
            return False
        if self.pos[1] < min(y1, y2) or self.pos[1] > max(y1, y2):
            return False
        return True

    def collide_with_line_y(self, y, x1, x2):
        if self.pos[1] + self.radius < y or self.pos[1] - self.radius > y:
            return False
        if self.pos[0] < min(x1, x2) or self.pos[0] > max(x1, x2):
            return False
        return True

    def collide_with_lines_y(self, lines):
        for line in lines:
            y, x1, x2 = line
            if self.collide_with_line_y(y, x1, x2):
                return line
        return None

    def collide_with_lines_x(self, lines):
        for line in lines:
            x, y1, y2 = line
            if self.collide_with_line_x(x, y1, y2):
                return line
        return None

    def resolve_x_lines_collision(self, x_line):
        px, py = self.pos

        x, y1, y2 = x_line
        if self.collide_with_line_x(x, y1, y2):
            if px < x:
                px = x - self.radius
            else:
                px = x + self.radius

        self.pos = (int(px), int(py))

    def resolve_y_lines_collision(self, y_line):
        px, py = self.pos

        y, x1, x2 = y_line
        if self.collide_with_line_y(y, x1, x2):
            if py < y:
                py = y - self.radius
            else:
                py = y + self.radius

        self.pos = (int(px), int(py))


class Game:
    def __init__(self, title, window_size, fps):
        self.title = title
        self.window_size = window_size
        self.FPS = fps

        pygame.init()
        self.screen = pygame.display.set_mode(self.window_size)
        self.window_rect = pygame.Rect((0, 0), self.window_size)
        self.clock = pygame.time.Clock()
        pygame.display.set_caption(self.title)

        self.running = True

        self.frame_number = 0

        self.save_dir = os.path.dirname(__file__)
        save_files = glob.glob(os.path.join(self.save_dir, "*.json"))

        self.lines_x = [(300, 100, 500), (700, 100, 500)]
        self.lines_y = [(100, 300, 700), (500, 300, 650)]
        self.doors_x = []
        self.doors_y = [((500, 650, 700), True)]
        self.points = self.generate_points_from_lines()

        self.players = []
        colors = [(255, 0, 0), (0, 255, 0), (0, 0, 255), (128, 0, 128), (255, 128, 0)]
        for idx, save_file in enumerate(save_files):
            with open(save_file, "r") as f:
                data = json.load(f)
            start_pos = tuple(data.get("start_pos", (0, 0)))
            input_history = data.get("inputs", [])
            color = data.get("starting_color", (0, 0, 0))
            inventory = data.get("starting_inventory", [False, False, 0, 0])
            player = PlayerOld(
                start_pos,
                color=color,
                input_history=input_history,
                inventory=inventory,
                world_doors=[self.doors_x, self.doors_y],
            )
            self.players.append(player)

        self.player = PlayerOld(
            ((len(save_files) * 100) + 100, 0),
            color=random.choice(colors),
            inventory=[False, True, 0, 0],
            world_doors=[self.doors_x, self.doors_y],
        )
        self.players.append(self.player)

    def run(self):
        while self.running:
            self.do_frame()
        self.quit_pygame()

    def do_frame(self):
        self.handle_events()
        self.game_logic()

        self.draw()
        pygame.display.update(self.window_rect)

        self.clock.tick(self.FPS)
        self.frame_number += 1

    def quit_pygame(self):
        save_path = os.path.join(
            os.path.dirname(__file__),
            str(len(self.players)) + "last_input_history.json",
        )
        self.player.save_input_history(save_path)
        pygame.quit()

    def handle_events(self):
        middle_click = False
        for event in pygame.event.get():
            if event.type == pygame.QUIT:
                self.running = False
            if event.type == pygame.MOUSEBUTTONUP:
                if event.button == 2:
                    middle_click = True


        mouse_pos = pygame.mouse.get_pos()
        left_click, _, right_click = pygame.mouse.get_pressed()

        mouse_direction = math.degrees(
            math.atan2(
                mouse_pos[1] - self.window_size[1] // 2,
                mouse_pos[0] - self.window_size[0] // 2,
            )
        )

        self.player.move(
            left_click, middle_click, right_click, mouse_direction, 5, record=True
        )

    def generate_points_from_lines(self):
        points = []
        for x, y1, y2 in self.lines_x:
            points.append((x, y1))
            points.append((x, y2))
        for y, x1, x2 in self.lines_y:
            points.append((x1, y))
            points.append((x2, y))
        for door, is_open in self.doors_x:
            if not is_open:
                x, y1, y2 = door
                points.append((x, y1))
                points.append((x, y2))
        for door, is_open in self.doors_y:
            if not is_open:
                y, x1, x2 = door
                points.append((x1, y))
                points.append((x2, y))
        return points

    def get_camera_offset(self):
        cx = self.window_size[0] // 2
        cy = self.window_size[1] // 2
        px, py = self.player.pos
        return (cx - px, cy - py)

    def draw(self):
        self.screen.fill((255, 255, 255))
        offset = self.get_camera_offset()
        ox, oy = offset

        for x, y1, y2 in self.lines_x:
            pygame.draw.line(
                self.screen, (0, 0, 0), (x + ox, y1 + oy), (x + ox, y2 + oy), 3
            )
        for y, x1, x2 in self.lines_y:
            pygame.draw.line(
                self.screen, (0, 0, 0), (x1 + ox, y + oy), (x2 + ox, y + oy), 3
            )
        for door, is_open in self.doors_x:
            x, y1, y2 = door
            color = (0, 255, 0) if is_open else (255, 0, 0)
            pygame.draw.line(
                self.screen, color, (x + ox, y1 + oy), (x + ox, y2 + oy), 3
            )
        for door, is_open in self.doors_y:
            y, x1, x2 = door
            color = (0, 255, 0) if is_open else (255, 0, 0)
            pygame.draw.line(
                self.screen, color, (x1 + ox, y + oy), (x2 + ox, y + oy), 3
            )
        for player in self.players:
            player.draw(self.screen, offset=offset)

    def game_logic(self):
        for player in self.players:
            if player is not self.player:
                try:
                    shoot, unlock, move, direction_degrees, distance = (
                        player.input_history[self.frame_number]
                    )
                    player.move(shoot, unlock, move, direction_degrees, distance)
                except IndexError:
                    pass

        for player in self.players:
            lines_x = self.lines_x + [
                door for door, is_open in self.doors_x if not is_open
            ]
            lines_y = self.lines_y + [
                door for door, is_open in self.doors_y if not is_open
            ]

            x_line = player.collide_with_lines_x(lines_x)
            if x_line:
                player.resolve_x_lines_collision(x_line)
            y_line = player.collide_with_lines_y(lines_y)
            if y_line:
                player.resolve_y_lines_collision(y_line)

            for point in self.points:
                if player.collide_with_point(point):
                    player.resolve_point_collision(point)

        for i, player in enumerate(self.players):
            for j in range(i + 1, len(self.players)):
                other = self.players[j]
                if player.collide_with_player(other):
                    player.resolve_player_collision(other)


if __name__ == "__main__":
    
    h= HorizontalLine(24394)
    h.translate()
    print(h.start_position)

    new_game = Game("Game", (1000, 600), 30)
    new_game.run()
