#version 120

uniform bool    u_round;

varying float   var_hover;
varying float   var_size;

void main()
{
    vec2 pixel = gl_PointCoord * var_size;
    vec3 fill = mix(gl_Color.rgb, vec3(1.0), var_hover * 0.5);

    if (u_round)
    {
        float edge = var_size * 0.5 - length(pixel - var_size * 0.5) + 0.5;

        gl_FragColor = vec4(fill * clamp(edge - 1.0, 0.0, 1.0), gl_Color.a * clamp(edge, 0.0, 1.0));
        return;
    }

    if (min(pixel.x, pixel.y) < 1.0 || max(pixel.x, pixel.y) > var_size - 1.0)
    {
        gl_FragColor = vec4(0.0, 0.0, 0.0, gl_Color.a);
        return;
    }

    gl_FragColor = vec4(fill, gl_Color.a);
}
