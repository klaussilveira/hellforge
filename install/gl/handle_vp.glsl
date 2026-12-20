#version 120

uniform vec2    u_pointer;
uniform vec2    u_viewport;
uniform float   u_hover_radius;

varying float   var_hover;
varying float   var_size;

void main()
{
    gl_Position = gl_ModelViewProjectionMatrix * gl_Vertex;

    vec2 distance = abs(gl_Position.xy / gl_Position.w - u_pointer) * u_viewport * 0.5;

    var_hover = (gl_Position.w > 0.0 && max(distance.x, distance.y) <= u_hover_radius) ? 1.0 : 0.0;
    var_size = gl_Point.size + var_hover * 4.0;

    float halfPixel = mod(var_size, 2.0) * 0.5;
    vec2 window = (gl_Position.xy / gl_Position.w * 0.5 + 0.5) * u_viewport;
    vec2 snapped = floor(window + 0.5 - halfPixel) + halfPixel;

    gl_Position.xy = (snapped / u_viewport * 2.0 - 1.0) * gl_Position.w;
    gl_PointSize = var_size;
    gl_FrontColor = gl_Color;
}
