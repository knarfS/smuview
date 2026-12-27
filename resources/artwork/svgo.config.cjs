module.exports = {
    multipass: true,
    plugins: [
        {
            name: 'preset-default',
            params: {
                overrides: {
                    // Keep meta data
                    removeMetadata: false,
                    // Without viewBox, the SVG may not scale properly, obsolete with svgo 4
                    removeViewBox: false,
                    convertPathData: { floatPrecision: 3 },
                    cleanupNumericValues: { floatPrecision: 3 }
                }
            }
        }
    ]
};
