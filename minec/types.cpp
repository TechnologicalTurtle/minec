// Unit containing additional datatypes such as vectors.
export module minec.types;

// integer Vector3
export struct vec3i
{
    int x = 0;
    int y = 0;
    int z = 0;

    vec3i(int x, int y, int z)
        :x(x), y(y), z(z) {
    }
};