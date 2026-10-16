class Shape {
    protected String color;

    public Shape(String color) {
        this.color = color;
    }
    public void display() {
        System.out.println("Color: " + color);
    }
}

class Circle extends Shape {
    private double radius;

    public Circle(String color, double radius) {
        super(color);
        this.radius = radius;
    }
    @Override
    public void display() {
        super.display();
        System.out.println("Area: " + (Math.PI * radius * radius));
    }
}

class Rectangle extends Shape {
    private double width, height;

    public Rectangle(String color, double width, double height) {
        super(color);
        this.width = width;
        this.height = height;
    }
    @Override
    public void display() {
        super.display();
        System.out.println("Area: " + (width * height));
    }
}

class quiz2 {
    public static void main(String[] args) {
        Circle c = new Circle("Red", 5);
        Rectangle r = new Rectangle("Blue", 4, 6);
        c.display();
        r.display();
    }
}