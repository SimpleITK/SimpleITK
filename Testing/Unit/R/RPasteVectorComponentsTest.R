## Pasting vector images with a different number of components must fail
library(SimpleITK)

dest <- Image(c(4, 4), "sitkVectorUInt8", 3)
src2 <- Image(c(2, 2), "sitkVectorUInt8", 2)
src3 <- Image(c(2, 2), "sitkVectorUInt8", 3)

mismatchError <- tryCatch({
    Paste(dest, src2, c(2, 2), c(0, 0), c(2, 2))
    FALSE
}, error = function(e) {
    TRUE
})

if (!mismatchError) {
    cat("Paste should have failed with a different number of components.\n")
    quit(save="no", status=1)
}

## matching number of components must still work
result <- Paste(dest, src3, c(2, 2), c(0, 0), c(2, 2))
if (result$GetNumberOfComponentsPerPixel() != 3) {
    cat("Paste with matching components produced an unexpected image.\n")
    quit(save="no", status=1)
}
