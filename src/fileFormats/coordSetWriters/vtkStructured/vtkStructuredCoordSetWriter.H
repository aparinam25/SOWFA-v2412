/*---------------------------------------------------------------------------*\
  =========                 |
  \\      /  F ield         | OpenFOAM: The Open Source CFD Toolbox
   \\    /   O peration     | Website:  https://openfoam.org
    \\  /    A nd           | Copyright (C) 2011-2018 OpenFOAM Foundation
     \\/     M anipulation  |
-------------------------------------------------------------------------------
License
    This file is part of OpenFOAM.

    OpenFOAM is free software: you can redistribute it and/or modify it
    under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    OpenFOAM is distributed in the hope that it will be useful, but WITHOUT
    ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
    FITNESS FOR A PARTICULAR PURPOSE.  See the GNU General Public License
    for more details.

    You should have received a copy of the GNU General Public License
    along with OpenFOAM.  If not, see <http://www.gnu.org/licenses/>.


Class
    Foam::coordSetWriters::vtkStructuredWriter

Description
    SOWFA writer for structured sample sets (e.g. arrayStructured): writes
    legacy VTK STRUCTURED_POINTS (origin + spacing, x varies fastest).
    Multiple sets/tracks are written as VTK POLYDATA.

    OpenFOAM v2412 port of SOWFA-6 vtkStructuredSetWriter, rewritten on the
    ESI coordSetWriter API. Output file per field:
        <rootdir>/<TIME>/<field>_<setName>.vtk

    Format options (formatOptions { vtkStructured { ... } }):
    \table
        Property    | Description                          | Required | Default
        precision   | Write precision                      | no  | 6
        roundDigits | Decimal digits used to detect unique
                      coordinates                          | no  | 3
    \endtable

SourceFiles
    vtkStructuredCoordSetWriter.C

\*---------------------------------------------------------------------------*/

#ifndef Foam_coordSetWriters_vtkStructuredWriter_H
#define Foam_coordSetWriters_vtkStructuredWriter_H

#include "coordSetWriter.H"

// * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * //

namespace Foam
{
namespace coordSetWriters
{

/*---------------------------------------------------------------------------*\
                    Class vtkStructuredWriter Declaration
\*---------------------------------------------------------------------------*/

class vtkStructuredWriter
:
    public coordSetWriter
{
    // Private Data

        unsigned precision_;
        label roundDigits_;


    // Private Member Functions

        template<class Type>
        fileName writeTemplate
        (
            const word& fieldName,
            const UPtrList<const Field<Type>>& fieldPtrs
        );

        template<class Type>
        fileName writeTemplate
        (
            const word& fieldName,
            const Field<Type>& vals
        );

        template<class Type>
        fileName writeTemplate
        (
            const word& fieldName,
            const List<Field<Type>>& fieldValues
        );

        template<class Type>
        void writeStructured
        (
            Ostream& os,
            const word& fieldName,
            const coordSet& pts,
            const Field<Type>& fld
        ) const;

        template<class Type>
        void writePolyData
        (
            Ostream& os,
            const word& fieldName,
            const UPtrList<const Field<Type>>& fieldPtrs
        ) const;


public:

    //- Runtime type information (no debug)
    TypeNameNoDebug("vtkStructured");


    // Constructors

        vtkStructuredWriter();

        explicit vtkStructuredWriter(const dictionary& options);

        vtkStructuredWriter
        (
            const coordSet& coords,
            const fileName& outputPath,
            const dictionary& options = dictionary()
        );

        vtkStructuredWriter
        (
            const UPtrList<coordSet>& tracks,
            const fileName& outputPath,
            const dictionary& options = dictionary()
        );


    //- Destructor
    virtual ~vtkStructuredWriter();


    // Member Functions

        //- Never buffers
        virtual bool buffering(const bool on);  // override

        //- Expected output path (without field prefix)
        virtual fileName path() const;  // override

        declareCoordSetWriterWriteMethod(label);
        declareCoordSetWriterWriteMethod(scalar);
        declareCoordSetWriterWriteMethod(vector);
        declareCoordSetWriterWriteMethod(sphericalTensor);
        declareCoordSetWriterWriteMethod(symmTensor);
        declareCoordSetWriterWriteMethod(tensor);
};


// * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * //

} // End namespace coordSetWriters
} // End namespace Foam

// * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * //

#endif

// ************************************************************************* //
